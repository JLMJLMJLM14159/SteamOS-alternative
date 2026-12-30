// SPDX-License-Identifier: GPL-2.0-or-later
// Updates & About. Bazzite's own updater does the updating; this starts it and shows what it did.
#include "common.h"

#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSysInfo>
#include <functional>

class ConsoleAbout : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList facts READ facts NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool restartNeeded READ restartNeeded NOTIFY changed)
    Q_PROPERTY(QString previous READ previous NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
public:
    ConsoleAbout(QObject *parent, const KPluginMetaData &data)
        : Page(parent, data)
    {
        refresh();
    }

    QVariantList facts() const
    {
        const auto row = [](const QString &name, const QString &value) { return QVariantMap{{u"name"_s, name}, {u"value"_s, value}}; };
        QVariantList result{row(u"System"_s, QSysInfo::prettyProductName())};
        if (!m_version.isEmpty()) {
            result << row(u"Version"_s, m_version);
        }
        result << row(u"Built on"_s, u"Bazzite, Fedora and KDE Plasma"_s);
        result << row(u"Kernel"_s, QSysInfo::kernelVersion());
        const auto first = [](const QString &path, const QString &pattern) {
            QFile file(path);
            const QString text = file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
            return QRegularExpression(pattern, QRegularExpression::MultilineOption).match(text).captured(1).trimmed();
        };
        const QString computer = first(u"/sys/class/dmi/id/product_name"_s, u"^(.+)$"_s);
        const QString processor = first(u"/proc/cpuinfo"_s, u"^model name\\s*:\\s*(.+)$"_s);
        const qint64 memory = first(u"/proc/meminfo"_s, u"^MemTotal:\\s*(\\d+)"_s).toLongLong() * 1024;
        if (!computer.isEmpty()) {
            result << row(u"Computer"_s, computer);
        }
        if (!processor.isEmpty()) {
            result << row(u"Processor"_s, processor);
        }
        if (memory > 0) {
            result << row(u"Memory"_s, QLocale().formattedDataSize(memory, 1, QLocale::DataSizeTraditionalFormat));
        }
        return result;
    }
    QString status() const { return m_status; }
    bool busy() const { return m_busy; }
    bool restartNeeded() const { return m_restartNeeded; }
    QString previous() const { return m_previous; } // empty when there's nothing to go back to
    bool available() const { return m_available; } // only on Bazzite and similar systems

    Q_INVOKABLE void update()
    {
        start(u"Updating. This can take a while, and you can keep using the computer."_s, u"systemctl"_s, {u"start"_s, u"--wait"_s, u"uupd-manual.service"_s},
              [this](bool ok) { return !ok ? u"The update didn't finish. Check your internet and try again."_s : m_restartNeeded ? u"The update is ready."_s : u"Everything is up to date."_s; });
    }
    Q_INVOKABLE void goBack()
    {
        start(u"Switching to the previous version…"_s, u"rpm-ostree"_s, {u"rollback"_s},
              [](bool ok) { return ok ? u"Done. The previous version starts after a restart."_s : u"Couldn't switch. Nothing was changed."_s; });
    }
    Q_INVOKABLE void restart() { tell(u"org.kde.LogoutPrompt"_s, u"/LogoutPrompt"_s, u"org.kde.LogoutPrompt"_s, u"promptReboot"_s); }

Q_SIGNALS:
    void changed();

private:
    void start(const QString &text, const QString &program, const QStringList &arguments, std::function<QString(bool)> result)
    {
        if (m_busy) {
            return;
        }
        m_busy = true;
        m_status = text;
        Q_EMIT changed();
        run(program, arguments, [this, result = std::move(result)](bool ok, const QByteArray &) {
            refresh([this, result, ok] {
                m_busy = false;
                m_status = result(ok);
            });
        });
    }
    void run(const QString &program, const QStringList &arguments, std::function<void(bool, const QByteArray &)> done)
    {
        auto *process = new QProcess(this);
        connect(process, &QProcess::finished, this, [process, done](int code, QProcess::ExitStatus status) {
            process->deleteLater();
            done(status == QProcess::NormalExit && code == 0, process->readAllStandardOutput());
        });
        connect(process, &QProcess::errorOccurred, this, [process, done](QProcess::ProcessError error) {
            if (error == QProcess::FailedToStart) {
                process->deleteLater();
                done(false, {});
            }
        });
        process->start(program, arguments);
    }
    // The first version in the list is the one that starts next.
    void refresh(std::function<void()> then = {})
    {
        run(u"rpm-ostree"_s, {u"status"_s, u"--json"_s}, [this, then = std::move(then)](bool ok, const QByteArray &output) {
            const QJsonArray versions = QJsonDocument::fromJson(output).object().value("deployments"_L1).toArray();
            m_available = ok && !versions.isEmpty();
            m_version.clear();
            m_previous.clear();
            m_restartNeeded = m_available && !versions.first().toObject().value("booted"_L1).toBool();
            bool afterBooted = false;
            for (const auto &value : versions) {
                const QJsonObject version = value.toObject();
                const QString name = describe(version);
                if (version.value("booted"_L1).toBool()) {
                    m_version = name;
                    afterBooted = true;
                } else if (afterBooted && m_previous.isEmpty()) {
                    m_previous = name;
                }
            }
            if (then) {
                then();
            }
            Q_EMIT changed();
        });
    }
    static QString describe(const QJsonObject &version)
    {
        const QString date = QLocale().toString(QDateTime::fromSecsSinceEpoch(version.value("timestamp"_L1).toInteger()).date(), QLocale::ShortFormat);
        const QString name = version.value("version"_L1).toString();
        return name.isEmpty() ? date : name + u" ("_s + date + u')';
    }

    QString m_status;
    QString m_version;
    QString m_previous;
    bool m_busy = false;
    bool m_restartNeeded = false;
    bool m_available = false;
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleAbout, "kcm_console_about.json")

#include "about.moc"
