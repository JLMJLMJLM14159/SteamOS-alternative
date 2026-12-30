// SPDX-License-Identifier: GPL-2.0-or-later
// Startup Apps: the shortcuts in ~/.config/autostart, which KDE opens at login.
#include "common.h"

#include <KApplicationTrader>
#include <KDesktopFile>
#include <QDir>
#include <QFile>
#include <QStandardPaths>

class ConsoleStartup : public Page
{
    Q_OBJECT
    Q_PROPERTY(QVariantList apps READ apps NOTIFY changed)
    Q_PROPERTY(QVariantList others READ others NOTIFY changed)
public:
    using Page::Page;

    QVariantList apps() const
    {
        QVariantList result;
        const QDir folder(this->folder());
        const QStringList files = folder.entryList({u"*.desktop"_s}, QDir::Files);
        for (const QString &file : files) {
            const KDesktopFile entry(folder.filePath(file));
            if (entry.desktopGroup().readEntry("Type") == "Application"_L1) {
                result << QVariantMap{{u"file"_s, file}, {u"name"_s, entry.readName()}, {u"icon"_s, entry.readIcon()}, {u"on"_s, !entry.desktopGroup().readEntry("Hidden", false)}};
            }
        }
        return byName(result);
    }
    // Installed apps that aren't in the list yet
    QVariantList others() const
    {
        QVariantList result;
        const QDir folder(this->folder());
        const KService::List services = KApplicationTrader::query([](const KService::Ptr &app) {
            return !app->noDisplay() && !app->categories().contains("Game"_L1);
        });
        for (const KService::Ptr &app : services) {
            const QString file = QFileInfo(app->entryPath()).fileName();
            if (!folder.exists(file)) {
                result << QVariantMap{{u"file"_s, app->storageId()}, {u"name"_s, app->name()}, {u"icon"_s, app->icon()}};
            }
        }
        return byName(result);
    }

    Q_INVOKABLE void setOn(const QString &file, bool on)
    {
        const QString path = folder() + u'/' + QFileInfo(file).fileName();
        if (QFile::exists(path)) {
            KDesktopFile entry(path);
            entry.desktopGroup().writeEntry("Hidden", !on);
            entry.sync();
        }
    }
    Q_INVOKABLE void add(const QString &id)
    {
        if (const auto app = KService::serviceByStorageId(id)) {
            const QString from = QStandardPaths::locate(QStandardPaths::ApplicationsLocation, app->entryPath());
            QDir().mkpath(folder());
            const QString to = folder() + u'/' + QFileInfo(app->entryPath()).fileName();
            if (QFile::copy(from.isEmpty() ? app->entryPath() : from, to)) { // never replaces a file
                QFile::setPermissions(to, QFile::ReadOwner | QFile::WriteOwner | QFile::ReadGroup | QFile::ReadOther);
            }
        }
        Q_EMIT changed();
    }

Q_SIGNALS:
    void changed();

private:
    static QString folder() { return QStandardPaths::writableLocation(QStandardPaths::GenericConfigLocation) + u"/autostart"_s; }
    static QVariantList byName(QVariantList list)
    {
        std::sort(list.begin(), list.end(), [](const QVariant &a, const QVariant &b) {
            return a.toMap().value(u"name"_s).toString().localeAwareCompare(b.toMap().value(u"name"_s).toString()) < 0;
        });
        return list;
    }
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleStartup, "kcm_console_startup.json")

#include "startup.moc"
