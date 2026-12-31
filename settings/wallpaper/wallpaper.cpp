// SPDX-License-Identifier: GPL-2.0-or-later
// Wallpaper: ours, or one of your own pictures, on the home screen and lock screen.
#include "common.h"

#include <QCryptographicHash>
#include <QDir>
#include <QDirIterator>
#include <QFileInfo>
#include <QImageReader>
#include <QStandardPaths>
#include <QUrl>

#include <algorithm>

static const QString s_ours = u"/usr/share/wallpapers/Vivid/"_s;
static const QString s_file = u"console-sessionrc"_s, s_group = u"Wallpaper"_s;

class ConsoleWallpaper : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList pictures READ pictures NOTIFY changed)
    Q_PROPERTY(QString current READ current NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
public:
    ConsoleWallpaper(QObject *parent, const KPluginMetaData &data)
        : Page(parent, data)
    {
        find();
    }

    QVariantList pictures() const { return m_pictures; }
    QString current() const { return config(s_file, {s_group}).readEntry("Picture", QString()); } // empty for ours
    QString problem() const { return m_problem; }

    Q_INVOKABLE void choose(const QString &picture)
    {
        m_problem.clear();
        QString image = s_ours;
        if (!picture.isEmpty()) {
            image = keep(picture);
            if (image.isEmpty()) {
                m_problem = u"That picture couldn't be opened."_s;
                Q_EMIT changed();
                return;
            }
        }
        const QString url = QUrl::fromLocalFile(image).toString(QUrl::FullyEncoded);
        QString safe = url;
        safe.replace(u'\'', u"%27"_s);
        const QString script = u"for (const desktop of desktops()) { desktop.wallpaperPlugin = 'org.kde.image'; "
                               "desktop.currentConfigGroup = ['Wallpaper', 'org.kde.image', 'General']; desktop.writeConfig('Image', '%1'); }"_s;
        ask(u"org.kde.plasmashell"_s, u"/PlasmaShell"_s, u"org.kde.PlasmaShell"_s, u"evaluateScript"_s, {script.arg(safe)}, [this, picture, image, url](const QString &error) {
            if (!error.isEmpty()) {
                m_problem = u"The wallpaper couldn't be changed: "_s + error;
            } else {
                KConfigGroup lock = config(u"kscreenlockerrc"_s, {u"Greeter"_s, u"Wallpaper"_s}).group(u"org.kde.image"_s).group(u"General"_s);
                lock.writeEntry("Image", url);
                lock.sync();
                save(s_file, {s_group}, "Picture", picture);
                // The last copy isn't needed any more
                const QDir copies(folder());
                for (const QFileInfo &copy : copies.entryInfoList({u"vivid-*"_s}, QDir::Files)) {
                    if (copy.filePath() != image) {
                        QFile::remove(copy.filePath());
                    }
                }
            }
            Q_EMIT changed();
        });
    }

Q_SIGNALS:
    void changed();

private:
    static QString folder() { return QStandardPaths::writableLocation(QStandardPaths::GenericDataLocation) + u"/wallpapers"_s; }
    // Uses a copy, so deleting or moving the original doesn't leave you with a black screen.
    static QString keep(const QString &picture)
    {
        const QFileInfo file(picture);
        if (!QImageReader(picture).canRead() || !QDir().mkpath(folder())) {
            return {};
        }
        const QByteArray name = QCryptographicHash::hash((picture + file.lastModified().toString(Qt::ISODateWithMs)).toUtf8(), QCryptographicHash::Sha1).toHex().left(12);
        const QString copy = folder() + u"/vivid-"_s + QString::fromLatin1(name) + u'.' + file.suffix().toLower();
        return QFile::exists(copy) || QFile::copy(picture, copy) ? copy : QString();
    }
    void find()
    {
        QStringList names;
        for (const QByteArray &type : QImageReader::supportedImageFormats()) {
            static const QByteArrayList wanted{"png", "jpg", "jpeg", "webp", "avif", "jxl", "heic", "bmp"};
            if (wanted.contains(type)) {
                names << u"*."_s + QString::fromLatin1(type);
            }
        }
        QFileInfoList files, screenshots;
        for (const auto place : {QStandardPaths::PicturesLocation, QStandardPaths::DownloadLocation}) {
            const QString folder = QStandardPaths::writableLocation(place);
            if (folder.isEmpty() || QDir(folder) == QDir::home()) {
                continue; // no such folder
            }
            QDirIterator all(folder, names, QDir::Files | QDir::Readable, QDirIterator::Subdirectories);
            for (int count = 0; all.hasNext() && count < 5000; ++count) {
                const QFileInfo file = all.nextFileInfo();
                (file.path().contains(u"/Screenshots"_s) ? screenshots : files) << file;
            }
        }
        const auto newest = [](const QFileInfo &a, const QFileInfo &b) { return a.lastModified() > b.lastModified(); };
        std::sort(files.begin(), files.end(), newest);
        std::sort(screenshots.begin(), screenshots.end(), newest);
        for (const QFileInfo &file : (files + screenshots).mid(0, 200)) {
            if (!QImageReader(file.filePath()).canRead()) {
                continue; // broken, or still downloading
            }
            m_pictures << QVariantMap{{u"path"_s, file.filePath()}, {u"url"_s, QUrl::fromLocalFile(file.filePath())}, {u"name"_s, file.completeBaseName()}};
        }
    }

    QVariantList m_pictures;
    QString m_problem;
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleWallpaper, "kcm_console_wallpaper.json")

#include "wallpaper.moc"
