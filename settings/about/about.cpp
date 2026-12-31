// SPDX-License-Identifier: GPL-2.0-or-later
// Updates & About. Bazzite's own updater does the updating; this starts it and shows what it's doing, from its log.
#include "common.h"
#include "updatelog.h"

#include <KService>
#include <QDateTime>
#include <QFile>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QProcess>
#include <QRegularExpression>
#include <QSysInfo>
#include <QTimer>
#include <functional>

// You start the first one. The other runs by itself every day.
static const QString s_manual = u"uupd-manual.service"_s, s_automatic = u"uupd.service"_s;

class ConsoleAbout : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList facts READ facts NOTIFY changed)
    Q_PROPERTY(QString status READ status NOTIFY changed)
    Q_PROPERTY(bool busy READ busy NOTIFY changed)
    Q_PROPERTY(bool restartNeeded READ restartNeeded NOTIFY changed)
    Q_PROPERTY(QString previous READ previous NOTIFY changed)
    Q_PROPERTY(bool available READ available NOTIFY changed)
    Q_PROPERTY(bool updating READ updating NOTIFY changed)
    Q_PROPERTY(int percent READ percent NOTIFY changed)
    Q_PROPERTY(QString now READ now NOTIFY changed)
    Q_PROPERTY(QString detail READ detail NOTIFY changed)
    Q_PROPERTY(QVariantList steps READ steps NOTIFY changed)
    Q_PROPERTY(QStringList log READ log NOTIFY changed)
    Q_PROPERTY(QDateTime started READ started NOTIFY changed)
    Q_PROPERTY(QString problem READ problem NOTIFY changed)
    Q_PROPERTY(QStringList news READ news NOTIFY changed)
public:
    ConsoleAbout(QObject *parent, const KPluginMetaData &data)
        : Page(parent, data)
    {
        refresh();
        // One may be running already: you closed Settings, or it started by itself.
        for (const QString &unit : {s_manual, s_automatic}) {
            look(unit, [this, unit](bool running, const QString &) {
                if (running) {
                    follow(unit);
                }
            });
        }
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

    // How the update is going
    bool updating() const { return m_updating; }
    int percent() const { return m_log.percent(); }
    QString now() const { return m_log.now().isEmpty() ? u"Starting the updater"_s : m_log.now(); }
    QString detail() const { return m_updating ? appName(m_log.detail()) : QString(); }
    QVariantList steps() const { return m_log.steps(); }
    QStringList log() const { return m_log.lines().mid(qMax(0, m_log.lines().size() - 16)); }
    QDateTime started() const { return m_log.started(); }
    QString problem() const { return m_problem; }
    QStringList news() const { return m_news; } // what the update changed

    Q_INVOKABLE void update() { follow(s_manual); }
    Q_INVOKABLE void goBack()
    {
        start(u"Switching to the previous version…"_s, u"rpm-ostree"_s, {u"rollback"_s},
              [](bool ok) { return ok ? u"Done. The previous version starts after a restart."_s : u"Couldn't switch. Nothing was changed."_s; });
    }
    Q_INVOKABLE void restart() { tell(u"org.kde.LogoutPrompt"_s, u"/LogoutPrompt"_s, u"org.kde.LogoutPrompt"_s, u"promptReboot"_s); }

Q_SIGNALS:
    void changed();

private:
    void look(const QString &unit, std::function<void(bool, const QString &)> done)
    {
        run(u"systemctl"_s, {u"show"_s, u"--property=ActiveState,InvocationID"_s, unit}, [done](bool, const QByteArray &output) {
            QString id;
            for (const QByteArray &line : output.split('\n')) {
                if (line.startsWith("InvocationID=")) {
                    id = QString::fromLatin1(line.mid(13).trimmed());
                }
            }
            done(output.contains("ActiveState=activating"), id);
        });
    }
    void follow(const QString &unit)
    {
        if (m_busy) {
            return;
        }
        m_busy = m_updating = true;
        m_status.clear();
        m_problem.clear();
        m_news.clear();
        m_log = {};
        Q_EMIT changed();
        // If it's running already, this waits for that one.
        run(u"systemctl"_s, {u"start"_s, u"--wait"_s, unit}, [this, unit](bool ok, const QByteArray &) {
            m_updating = false;
            // Its last lines can take a moment to arrive, so read the whole log again.
            QTimer::singleShot(500, this, [this, unit, ok] {
                look(unit, [this, unit, ok](bool, const QString &id) {
                    stopReading();
                    if (!m_run.isEmpty() || !id.isEmpty()) {
                        run(u"journalctl"_s, {u"--quiet"_s, u"--output=cat"_s, u"_SYSTEMD_INVOCATION_ID="_s + (m_run.isEmpty() ? id : m_run)}, [this, unit, ok](bool, const QByteArray &output) {
                            UpdateLog log;
                            for (const QByteArray &line : output.split('\n')) {
                                log.line(line);
                            }
                            if (!log.isEmpty() || log.alreadyRunning()) {
                                m_log = log;
                            }
                            finish(unit, ok);
                        });
                    } else {
                        finish(unit, ok);
                    }
                });
            });
        });
        m_run.clear();
        read(unit);
    }
    // Finds the log of this run as soon as there is one, then shows new lines as they come in.
    void read(const QString &unit)
    {
        look(unit, [this, unit](bool running, const QString &id) {
            if (!m_updating || m_reader) {
                return;
            }
            if (!running || id.isEmpty()) {
                QTimer::singleShot(500, this, [this, unit] { read(unit); });
                return;
            }
            m_run = id;
            m_reader = new QProcess(this);
            connect(m_reader, &QProcess::readyReadStandardOutput, this, [this, reader = m_reader] {
                while (reader->canReadLine()) {
                    m_log.line(reader->readLine());
                }
                Q_EMIT changed();
            });
            m_reader->start(u"journalctl"_s, {u"--quiet"_s, u"--output=cat"_s, u"--lines=all"_s, u"--follow"_s, u"_SYSTEMD_INVOCATION_ID="_s + id});
        });
    }
    void stopReading()
    {
        if (m_reader) {
            m_reader->disconnect(this);
            m_reader->kill();
            m_reader->deleteLater();
            m_reader = nullptr;
        }
    }
    void finish(const QString &unit, bool ok)
    {
        if (m_log.alreadyRunning()) {
            // The other one has it, so show that instead.
            const QString other = unit == s_manual ? s_automatic : s_manual;
            look(other, [this, other](bool running, const QString &) {
                m_busy = false;
                if (running) {
                    follow(other);
                } else {
                    m_status = u"Another update just finished."_s;
                    refresh();
                }
            });
            return;
        }
        m_problem = m_log.problem();
        if (!ok && m_problem.isEmpty()) {
            m_problem = u"The update didn't finish. Check your internet and try again."_s;
        }
        refresh([this] {
            QStringList apps;
            for (const QString &id : m_log.updated()) {
                apps << appName(id);
            }
            if (!apps.isEmpty()) {
                m_news << (apps.size() == 1 ? u"1 app updated: "_s : QString::number(apps.size()) + u" apps updated: "_s) + apps.join(u", "_s);
            }
            m_busy = false;
            m_status = m_restartNeeded ? u"The new version is ready. Restart whenever you like."_s
                : !m_problem.isEmpty() ? QString()
                : !apps.isEmpty()      ? u"Your apps are up to date, and there was no new version of Vivid."_s
                                       : u"Everything is already up to date."_s;
            if (m_restartNeeded) {
                compare();
            }
        });
    }
    // What's different in the new version
    void compare()
    {
        run(u"rpm-ostree"_s, {u"db"_s, u"diff"_s, u"--format=json"_s}, [this](bool ok, const QByteArray &output) {
            const QJsonArray changes = QJsonDocument::fromJson(output).object().value("pkgdiff"_L1).toArray();
            if (!ok || changes.isEmpty()) {
                return;
            }
            static const QHash<QString, QString> known{{u"kernel"_s, u"Linux kernel"_s}, {u"plasma-workspace"_s, u"KDE Plasma"_s}, {u"mesa-dri-drivers"_s, u"Graphics drivers"_s},
                                                       {u"steam"_s, u"Steam"_s}, {u"pipewire"_s, u"Sound"_s}};
            int others = 0;
            for (const auto &value : changes) {
                const QJsonArray change = value.toArray(); // name, kind, versions
                const auto version = [&](QLatin1StringView which) {
                    return change.at(2).toObject().value(which).toArray().at(1).toString().section(u'-', 0, 0).section(u':', -1);
                };
                const QString before = version("PreviousPackage"_L1), after = version("NewPackage"_L1), name = known.value(change.at(0).toString());
                if (!name.isEmpty() && !before.isEmpty() && !after.isEmpty() && before != after) {
                    m_news << u"%1 %2 → %3"_s.arg(name, before, after);
                } else {
                    ++others;
                }
            }
            if (others) {
                m_news << (others == 1 ? u"1 other part of the system changed"_s : u"%1 other parts of the system changed"_s.arg(others));
            }
            Q_EMIT changed();
        });
    }
    static QString appName(const QString &id)
    {
        const KService::Ptr app = id.contains(u'.') && !id.contains(u' ') ? KService::serviceByDesktopName(id) : KService::Ptr();
        return app ? app->name() : id;
    }
    void start(const QString &text, const QString &program, const QStringList &arguments, std::function<QString(bool)> result)
    {
        if (m_busy) {
            return;
        }
        m_busy = true;
        m_status = text;
        m_problem.clear();
        m_news.clear();
        m_log = {};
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

    UpdateLog m_log;
    QProcess *m_reader = nullptr;
    QString m_run; // which run's log to read
    QString m_problem;
    QStringList m_news;
    bool m_updating = false;
    QString m_status;
    QString m_version;
    QString m_previous;
    bool m_busy = false;
    bool m_restartNeeded = false;
    bool m_available = false;
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleAbout, "kcm_console_about.json")

#include "about.moc"
