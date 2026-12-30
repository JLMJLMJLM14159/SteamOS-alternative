// SPDX-License-Identifier: GPL-2.0-or-later
// Holds new screenshots in memory until you copy, save or cancel them.
#include <QClipboard>
#include <QDBusConnection>
#include <QDBusUnixFileDescriptor>
#include <QDateTime>
#include <QDir>
#include <QGuiApplication>
#include <QImage>
#include <QMimeData>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickImageProvider>
#include <QQuickWindow>
#include <QStandardPaths>
#include <QTimer>

#include <sys/mman.h>
#include <sys/stat.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

class Shots : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.consolesession.Screenshot")
    Q_PROPERTY(int count READ count NOTIFY changed)
    Q_PROPERTY(int serial READ serial NOTIFY changed)
    Q_PROPERTY(QString message READ message NOTIFY changed)
public:
    int count() const { return int(m_images.size()); }
    int serial() const { return m_serial; }
    QString message() const { return m_message; }
    QImage first() const { return m_images.value(0); }

    Q_INVOKABLE void copy()
    {
        if (!m_images.isEmpty()) {
            QGuiApplication::clipboard()->setImage(m_images.first());
            next();
        }
    }
    Q_INVOKABLE void save()
    {
        if (m_images.isEmpty()) {
            return;
        }
        QDir folder(QStandardPaths::writableLocation(QStandardPaths::PicturesLocation) + u"/Screenshots"_s);
        const QString name = u"Screenshot "_s + QDateTime::currentDateTime().toString(u"yyyy-MM-dd HH.mm.ss"_s);
        QString path = folder.filePath(name + u".png"_s);
        for (int copy = 2; QFile::exists(path); ++copy) {
            path = folder.filePath(u"%1 (%2).png"_s.arg(name).arg(copy));
        }
        if (!folder.mkpath(u"."_s) || !m_images.first().save(path)) {
            QFile::remove(path);
            m_message = u"Couldn't save it. Is the disk full?"_s;
            Q_EMIT changed();
            return;
        }
        next();
    }
    Q_INVOKABLE void cancel() { next(); }
    Q_INVOKABLE void cancelAll()
    {
        m_images.clear();
        next();
    }

public Q_SLOTS:
    Q_SCRIPTABLE void Add(const QDBusUnixFileDescriptor &picture, int width, int height, int stride, int format)
    {
        struct stat info = {};
        const int fd = picture.fileDescriptor();
        const qint64 size = qint64(stride) * height;
        if (width <= 0 || height <= 0 || stride <= 0 || width > 32768 || height > 32768 || format <= QImage::Format_Invalid
            || format >= QImage::NImageFormats || fstat(fd, &info) != 0 || info.st_size < size
            || qint64(stride) * 8 < qint64(width) * QImage::toPixelFormat(QImage::Format(format)).bitsPerPixel()) {
            return;
        }
        void *data = mmap(nullptr, size, PROT_READ, MAP_PRIVATE, fd, 0);
        if (data == MAP_FAILED) {
            return;
        }
        m_images << QImage(static_cast<const uchar *>(data), width, height, stride, QImage::Format(format)).convertToFormat(QImage::Format_RGB32);
        munmap(data, size);
        m_message.clear();
        ++m_serial;
        Q_EMIT changed();
    }

Q_SIGNALS:
    void changed();

private:
    void next()
    {
        if (!m_images.isEmpty()) {
            m_images.removeFirst();
        }
        m_message.clear();
        ++m_serial;
        Q_EMIT changed();
    }

    QList<QImage> m_images;
    QString m_message;
    int m_serial = 0;
};

class Provider : public QQuickImageProvider
{
public:
    explicit Provider(Shots *shots)
        : QQuickImageProvider(QQuickImageProvider::Image)
        , m_shots(shots)
    {
    }
    QImage requestImage(const QString &, QSize *size, const QSize &) override
    {
        const QImage image = m_shots->first();
        *size = image.size();
        return image;
    }

private:
    Shots *m_shots;
};

int main(int argc, char **argv)
{
    QGuiApplication app(argc, argv);
    app.setApplicationName(u"console-screenshot"_s);
    app.setApplicationDisplayName(u"Screenshot"_s);
    app.setDesktopFileName(u"org.consolesession.screenshot"_s);
    app.setQuitOnLastWindowClosed(false);

    Shots shots;
    QQmlApplicationEngine engine;
    engine.addImageProvider(u"shot"_s, new Provider(&shots));
    engine.rootContext()->setContextProperty(u"shots"_s, &shots);
    engine.loadFromModule("org.consolesession.screenshot", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }

    // A copied picture lives in this app, so stay (without a window) until something else is copied.
    const auto quitWhenDone = [&] {
        if (shots.count() == 0 && !QGuiApplication::clipboard()->ownsClipboard()) {
            app.quit();
        }
    };
    QObject::connect(QGuiApplication::clipboard(), &QClipboard::dataChanged, &app, quitWhenDone);
    QObject::connect(&shots, &Shots::changed, &app, [&] {
        QTimer::singleShot(1000, &app, quitWhenDone);
    });

    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject(u"/Screenshot"_s, &shots, QDBusConnection::ExportScriptableSlots);
    if (!bus.registerService(u"org.consolesession.Screenshot"_s)) {
        return 2;
    }
    QTimer::singleShot(10000, &app, quitWhenDone);
    return app.exec();
}

#include "main.moc"
