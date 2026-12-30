// SPDX-License-Identifier: GPL-2.0-or-later
#include "apps.h"

#include <KIO/ApplicationLauncherJob>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDebug>
#include <QIcon>
#include <QtConcurrentRun>
#include <taskmanager/abstracttasksmodel.h>
#include <taskmanager/tasksmodel.h>

#include <csignal>
#include <unistd.h>

using namespace Qt::StringLiterals;
using TaskRole = TaskManager::AbstractTasksModel;

static QString withoutSuffix(QString id)
{
    if (id.endsWith(".desktop"_L1)) {
        id.chop(8);
    }
    return id;
}

Apps::Apps(QObject *parent)
    : QObject(parent)
    , m_tasks(new TaskManager::TasksModel(this))
{
    m_tasks->setGroupMode(TaskManager::TasksModel::GroupDisabled);
    m_tasks->setSortMode(TaskManager::TasksModel::SortDisabled);
    m_rebuild.setSingleShot(true);
    m_rebuild.setInterval(20);
    connect(&m_rebuild, &QTimer::timeout, this, &Apps::rebuild);
    const auto later = [this] {
        if (!m_rebuild.isActive()) {
            m_rebuild.start();
        }
    };
    connect(m_tasks, &QAbstractItemModel::dataChanged, this, later);
    connect(m_tasks, &QAbstractItemModel::rowsInserted, this, later);
    connect(m_tasks, &QAbstractItemModel::rowsRemoved, this, later);
    connect(m_tasks, &QAbstractItemModel::modelReset, this, later);
    later();
}

KService::Ptr Apps::service(const QString &key)
{
    if (KService::Ptr found = KService::serviceByDesktopName(key)) {
        return found;
    }
    if (KService::Ptr found = KService::serviceByStorageId(key + u".desktop"_s)) {
        return found;
    }
    // Steam names game windows "steam_app_123"; our library has the matching shortcut.
    if (key.startsWith("steam_app_"_L1)) {
        return KService::serviceByStorageId(u"console-library-steam-"_s + key.mid(10) + u".desktop"_s);
    }
    return KService::serviceByDesktopName(key.toLower());
}

void Apps::rebuild()
{
    static const QSet<QString> ignored{u"plasmashell"_s, u"org.kde.plasmashell"_s, u"org.consolesession.menu"_s, u"kwin_wayland"_s, u"org.kde.kwin"_s};
    QList<Window> windows;
    QHash<QString, AppEntry> found;
    for (int row = 0; row < m_tasks->rowCount(); ++row) {
        const QModelIndex index = m_tasks->index(row, 0);
        if (!index.data(TaskRole::IsWindow).toBool() || index.data(TaskRole::SkipTaskbar).toBool()) {
            continue;
        }
        Window window;
        window.index = index;
        window.pid = index.data(TaskRole::AppPid).toInt();
        window.active = index.data(TaskRole::IsActive).toBool();
        window.fullScreen = index.data(TaskRole::IsFullScreen).toBool();
        window.lastUsed = index.data(TaskRole::LastActivated).toDateTime();
        const QUrl url = index.data(TaskRole::LauncherUrlWithoutIcon).toUrl();
        window.key = url.scheme() == "applications"_L1 ? withoutSuffix(url.path()) : withoutSuffix(index.data(TaskRole::AppId).toString());
        if (window.key.isEmpty()) {
            window.key = u"window-of-%1"_s.arg(window.pid);
        }
        if (ignored.contains(window.key.toLower())) {
            continue;
        }
        if (!found.contains(window.key)) {
            const KService::Ptr app = service(window.key);
            QString name = app ? app->name() : index.data(TaskRole::AppName).toString();
            if (name.isEmpty()) {
                name = index.data(Qt::DisplayRole).toString();
            }
            if (!m_icons.contains(window.key)) {
                const QVariant icon = app && !app->icon().isEmpty() ? QVariant(app->icon()) : index.data(Qt::DecorationRole);
                m_icons.insert(window.key, icon);
            }
            found.insert(window.key, {window.key, name, m_icons.value(window.key)});
            if (!m_openedAt.contains(window.key)) {
                m_openedAt.insert(window.key, QDateTime::currentDateTime());
            }
        }
        // Stays red until you view the app, even if the app itself stops asking.
        if (index.data(TaskRole::IsDemandingAttention).toBool() && !window.active) {
            m_attention.insert(window.key);
        }
        windows << window;
    }
    m_windows = windows;

    QString active;
    for (const Window &window : std::as_const(m_windows)) {
        if (window.active) {
            active = window.key;
            m_attention.remove(window.key);
        }
    }
    const QString previous = m_current;
    if (!m_held || !found.contains(m_current)) {
        m_current = m_held ? QString() : active;
    }
    m_openedAt.removeIf([&](const auto &item) { return !found.contains(item.key()); });
    m_icons.removeIf([&](const auto &item) { return !found.contains(item.key()); });
    // Forget apps that closed, but keep marks for ones whose window is still on its way.
    const QList<AppEntry> before = m_open.entries();
    for (const AppEntry &entry : before) {
        if (!found.contains(entry.key) && !m_backgroundApps.contains(entry.key)) {
            m_attention.remove(entry.key);
        }
    }
    for (AppEntry &entry : found) {
        entry.attention = m_attention.contains(entry.key);
        entry.current = entry.key == m_current;
    }
    m_open.update(found.values());

    QList<AppEntry> hidden = m_background.entries();
    hidden.removeIf([&](const AppEntry &entry) { return found.contains(entry.key); });
    for (AppEntry &entry : hidden) {
        entry.attention = m_attention.contains(entry.key);
    }
    m_background.update(hidden);

    if (previous != m_current || m_held) {
        Q_EMIT currentChanged();
    }
    if (!m_held) {
        if (const bool home = m_current.isEmpty(); home != m_homeShown) {
            m_homeShown = home;
            Q_EMIT homeScreenShownChanged(home);
        }
    }
}

QVariantMap Apps::current() const
{
    for (const AppEntry &entry : m_open.entries()) {
        if (entry.key == m_current) {
            return {{u"key"_s, entry.key}, {u"name"_s, entry.name}, {u"icon"_s, entry.icon},
                    {u"game"_s, currentIsGame()}, {u"since"_s, m_openedAt.value(entry.key)}};
        }
    }
    return {};
}

bool Apps::currentIsGame() const
{
    if (m_current.isEmpty()) {
        return false;
    }
    if (const KService::Ptr app = service(m_current)) {
        return app->categories().contains("Game"_L1);
    }
    if (m_current.startsWith("steam_app_"_L1)) {
        return true;
    }
    return std::any_of(m_windows.begin(), m_windows.end(), [this](const Window &window) {
        return window.key == m_current && window.fullScreen;
    });
}

void Apps::holdCurrent(bool hold)
{
    if (hold && !m_held) {
        rebuild(); // take in the latest changes before freezing
    }
    m_held = hold;
    m_rebuild.start();
}

void Apps::activate(const QString &key)
{
    const Window *best = nullptr;
    for (const Window &window : std::as_const(m_windows)) {
        if (window.key == key && window.index.isValid() && (!best || window.lastUsed > best->lastUsed)) {
            best = &window;
        }
    }
    m_attention.remove(key);
    if (best) {
        m_tasks->requestActivate(best->index);
        m_rebuild.start();
        return;
    }
    // In the background: ask its tray icon to open it, or start it again, which shows the running one.
    const TrayItem tray = m_backgroundApps.value(key).tray;
    const KService::Ptr app = service(key);
    if (!tray.service.isEmpty()) {
        auto message = QDBusMessage::createMethodCall(tray.service, tray.path, u"org.kde.StatusNotifierItem"_s, u"Activate"_s);
        message << 0 << 0;
        auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message, 1000), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, app] {
            watcher->deleteLater();
            if (watcher->isError()) {
                launch(app);
            }
        });
    } else {
        launch(app);
    }
}

void Apps::launch(const KService::Ptr &service)
{
    if (service) {
        qInfo() << "Starting" << service->storageId();
        (new KIO::ApplicationLauncherJob(service))->start();
    }
}

void Apps::activateOrLaunch(const KService::Ptr &service)
{
    if (!service) {
        return;
    }
    const QList<AppEntry> running = m_open.entries() + m_background.entries();
    for (const AppEntry &entry : running) {
        if (ProcessTable::sameApp(entry.key, service->storageId()) || ProcessTable::sameApp(entry.key, service->desktopEntryName())) {
            activate(entry.key);
            return;
        }
    }
    launch(service);
}

void Apps::switchBy(int step)
{
    const QString next = m_open.neighbour(m_current, step);
    if (!next.isEmpty()) {
        activate(next);
    }
}

QList<int> Apps::windowPids(const QString &exceptKey) const
{
    QList<int> pids;
    for (const Window &window : m_windows) {
        if (window.key != exceptKey) {
            pids << window.pid;
        }
    }
    return pids;
}

QSet<int> Apps::processesOf(const ProcessTable &table, const QString &key) const
{
    QSet<int> result;
    const QList<int> others = windowPids(key);
    for (const Window &window : m_windows) {
        if (window.key == key) {
            result += table.processesOf(window.pid, key, others);
        }
    }
    for (const int pid : table.mainProcesses(m_backgroundApps.value(key).processes)) {
        result += table.processesOf(pid, key, others);
    }
    return result;
}

void Apps::close(const QString &key)
{
    bool hadWindow = false;
    const QList<Window> windows = m_windows;
    for (const Window &window : windows) {
        if (window.key == key && window.index.isValid()) {
            m_tasks->requestClose(window.index); // the same as clicking X
            hadWindow = true;
        }
    }
    if (!hadWindow) {
        const ProcessTable table = ProcessTable::read(u"/proc"_s, int(getuid()));
        for (const int pid : table.mainProcesses(processesOf(table, key))) {
            ::kill(pid, SIGTERM); // asks it to quit; the app can still save
        }
    }
    QTimer::singleShot(800, this, &Apps::refreshBackground);
}

bool Apps::forceQuit(const QString &key)
{
    const ProcessTable table = ProcessTable::read(u"/proc"_s, int(getuid()));
    const QSet<int> processes = processesOf(table, key);
    qInfo() << "Force quitting" << key << "processes" << processes;
    for (const int pid : processes) {
        ::kill(pid, SIGKILL);
    }
    QTimer::singleShot(400, this, &Apps::refreshBackground);
    return !processes.isEmpty();
}

void Apps::showHome()
{
    const QList<Window> windows = m_windows;
    for (const Window &window : windows) {
        if (window.index.isValid() && !window.index.data(TaskRole::IsMinimized).toBool()) {
            m_tasks->requestToggleMinimized(window.index);
        }
    }
}

void Apps::markAttention(const QString &key)
{
    if (!key.isEmpty() && key != m_current) {
        m_attention.insert(key);
        m_rebuild.start();
    }
}

QString Apps::keyFor(const QString &appId, int pid) const
{
    const QList<AppEntry> known = m_open.entries() + m_background.entries();
    for (const AppEntry &entry : known) {
        if (ProcessTable::sameApp(entry.key, appId)) {
            return entry.key;
        }
    }
    if (pid > 1) {
        const ProcessTable table = ProcessTable::read(u"/proc"_s, int(getuid()));
        for (int current = pid; const Process *process = table.find(current); current = process->parent) {
            for (const Window &window : m_windows) {
                if (window.pid == current) {
                    return window.key;
                }
            }
            if (current == process->parent) {
                break;
            }
        }
        if (const Process *process = table.find(pid)) {
            const QString id = ProcessTable::appIdOfUnit(process->unit);
            for (const AppEntry &entry : known) {
                if (ProcessTable::sameApp(entry.key, id)) {
                    return entry.key;
                }
            }
        }
    }
    for (const AppEntry &entry : known) {
        if (!appId.isEmpty() && entry.name.compare(appId, Qt::CaseInsensitive) == 0) {
            return entry.key;
        }
    }
    return {};
}

static QList<TrayItem> readTray()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    const auto property = [&](const QString &service, const QString &path, const QString &interface, const QString &name) {
        auto message = QDBusMessage::createMethodCall(service, path, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
        message << interface << name;
        const QDBusMessage reply = bus.call(message, QDBus::Block, 300);
        return reply.arguments().isEmpty() || reply.type() != QDBusMessage::ReplyMessage ? QVariant()
                                                                                        : reply.arguments().first().value<QDBusVariant>().variant();
    };
    QList<TrayItem> items;
    const QString watcher = u"org.kde.StatusNotifierWatcher"_s;
    const QStringList names = property(watcher, u"/StatusNotifierWatcher"_s, watcher, u"RegisteredStatusNotifierItems"_s).toStringList();
    for (const QString &name : names) {
        TrayItem item;
        const qsizetype slash = name.indexOf(u'/');
        item.service = slash < 0 ? name : name.left(slash);
        item.path = slash < 0 ? u"/StatusNotifierItem"_s : name.mid(slash);
        item.pid = int(bus.interface()->servicePid(item.service).value());
        const QString interface = u"org.kde.StatusNotifierItem"_s;
        item.id = property(item.service, item.path, interface, u"Id"_s).toString();
        item.title = property(item.service, item.path, interface, u"Title"_s).toString();
        items << item;
    }
    return items;
}

void Apps::refreshBackground()
{
    if (m_scanning) {
        return;
    }
    m_scanning = true;
    // Slow apps can take a moment to answer, so ask away from the interface.
    QtConcurrent::run([] {
        return std::pair(ProcessTable::read(u"/proc"_s, int(getuid())), readTray());
    }).then(this, [this](const std::pair<ProcessTable, QList<TrayItem>> &result) {
        m_scanning = false;
        applyBackground(result.first, result.second);
    });
}

void Apps::applyBackground(const ProcessTable &table, const QList<TrayItem> &tray)
{
    QHash<QString, Background> apps;
    const QHash<QString, QSet<int>> units = table.appUnits();
    for (auto it = units.begin(); it != units.end(); ++it) {
        const KService::Ptr app = service(ProcessTable::appIdOfUnit(it.key()));
        if (app && !app->noDisplay() && app->isApplication()) {
            apps[app->desktopEntryName()].processes += it.value();
        }
    }
    for (const TrayItem &item : tray) {
        const Process *process = table.find(item.pid);
        // Tray icons that belong to the desktop itself don't come from an app.
        if (!process) {
            continue;
        }
        KService::Ptr app = service(ProcessTable::appIdOfUnit(process->unit));
        if (!app || !apps.contains(app->desktopEntryName())) {
            // Started some other way, such as from a terminal: go by the names it gives itself.
            app = service(item.id);
            if (!app) {
                app = service(process->command);
            }
            if (!app || app->noDisplay() || !app->isApplication()) {
                continue;
            }
            QList<int> others;
            for (const Window &window : std::as_const(m_windows)) {
                others << window.pid;
            }
            const QSet<int> processes = table.processesOf(item.pid, app->desktopEntryName(), others);
            if (processes.isEmpty()) {
                continue; // part of the desktop
            }
            apps[app->desktopEntryName()].processes += processes;
        }
        apps[app->desktopEntryName()].tray = item;
    }
    QList<AppEntry> entries;
    for (auto it = apps.begin(); it != apps.end();) {
        const bool hasWindow = std::any_of(m_windows.begin(), m_windows.end(), [&](const Window &window) {
            return ProcessTable::sameApp(window.key, it.key());
        });
        // Skip leftovers with no real process, such as an empty sandbox.
        if (hasWindow || table.mainProcesses(it->processes).isEmpty()) {
            it = apps.erase(it);
            continue;
        }
        const KService::Ptr app = service(it.key());
        entries << AppEntry{it.key(), app->name(), app->icon(), m_attention.contains(it.key()), false};
        ++it;
    }
    m_backgroundApps = apps;
    m_background.update(entries);
}
