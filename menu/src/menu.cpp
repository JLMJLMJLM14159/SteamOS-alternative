// SPDX-License-Identifier: GPL-2.0-or-later
#include "menu.h"

#include "apps.h"
#include "catalog.h"
#include "finder.h"
#include "keyboards.h"
#include "notifications.h"
#include "screenshot.h"
#include "sound.h"
#include "system.h"
#include "../../settings/links.h"

#include <KConfigGroup>
#include <KGlobalAccel>
#include <KGlobalShortcutInfo>
#include <KIO/CommandLauncherJob>
#include <KIO/OpenUrlJob>
#include <KSharedConfig>
#include <KSycoca>
#include <QAction>
#include <QClipboard>
#include <QCoreApplication>
#include <QDir>
#include <QGuiApplication>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QIcon>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QKeyEvent>
#include <QStandardPaths>
#include <QWindow>

using namespace Qt::StringLiterals;

static constexpr int DoublePressTime = 400;
static const QString s_component = u"console-menu"_s;
static const QStringList s_shortcuts{u"next-app"_s, u"previous-app"_s, u"screenshot"_s};

static KConfigGroup savedShortcuts()
{
    return KSharedConfig::openConfig(u"console-sessionrc"_s)->group(u"Borrowed Shortcuts"_s);
}

Menu::Menu(Apps *apps, Notifications *notifications, Sound *sound, System *system, Catalog *catalog, Keyboards *keyboards, QObject *parent)
    : QObject(parent)
    , m_apps(apps)
    , m_notifications(notifications)
    , m_sound(sound)
    , m_system(system)
    , m_catalog(catalog)
    , m_finder(new Finder(this))
    , m_keyboards(keyboards)
{
    connect(&m_gamepad, &Gamepad::action, this, &Menu::handlePad);
    if (KSharedConfig::openConfig(u"console-sessionrc"_s)->group(u"General"_s).readEntry("ControllerHelper", true)) {
        connect(apps, &Apps::homeScreenShownChanged, &m_gamepad, &Gamepad::setHomeScreenShown);
    }
    connect(notifications, &Notifications::opened, this, [this] { close(false); });
    m_backgroundTimer.setInterval(3000);
    connect(&m_backgroundTimer, &QTimer::timeout, apps, &Apps::refreshBackground);
    connect(&m_librarySync, &QProcess::finished, this, &Menu::loadApps);
    connect(KSycoca::self(), &KSycoca::databaseChanged, this, &Menu::loadApps);
    m_openAppsTimer.setSingleShot(true);
    m_openAppsTimer.setInterval(50);
    connect(&m_openAppsTimer, &QTimer::timeout, this, [this] {
        if (const QString now = OpenApps(); now != m_openApps) {
            m_openApps = now;
            Q_EMIT OpenAppsChanged(now);
        }
    });
    const auto later = [this] { m_openAppsTimer.start(); };
    connect(m_apps->open(), &QAbstractItemModel::rowsInserted, this, later);
    connect(m_apps->open(), &QAbstractItemModel::rowsRemoved, this, later);
    connect(m_apps->open(), &QAbstractItemModel::dataChanged, this, later);
    // An app can open or close while its options are showing.
    for (AppListModel *model : {m_apps->open(), m_apps->background()}) {
        connect(model, &QAbstractItemModel::rowsInserted, this, &Menu::refreshOptions);
        connect(model, &QAbstractItemModel::rowsRemoved, this, &Menu::refreshOptions);
    }
    connect(m_catalog, &Catalog::favouritesChanged, this, &Menu::refreshOptions);
    m_finder->setHome(QDir::homePath());
    connect(m_catalog, &Catalog::searchChanged, this, [this] { m_finder->search(m_catalog->search()); });
    connect(m_finder, &Finder::found, m_catalog, &Catalog::setExtras);
    connect(m_catalog, &Catalog::favouritesEdited, this, [this] { Q_EMIT FavouritesChanged(m_catalog->favouriteKeys()); });
}

Menu::~Menu()
{
    restoreShortcuts();
}

bool Menu::start()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject(u"/Menu"_s, this, QDBusConnection::ExportScriptableContents);
    if (!bus.registerService(u"org.consolesession.Menu"_s)) {
        return false;
    }
    addShortcut(s_shortcuts[0], u"Next open app"_s, Qt::ALT | Qt::Key_Tab, &Menu::NextApp);
    addShortcut(s_shortcuts[1], u"Previous open app"_s, Qt::ALT | Qt::SHIFT | Qt::Key_Tab, &Menu::PreviousApp);
    addShortcut(s_shortcuts[2], u"Take a screenshot"_s, Qt::Key_Print, &Menu::Screenshot);
    m_apps->refreshBackground();
    // The library tool only writes shortcuts it made itself.
    const QString tool = QStandardPaths::findExecutable(u"console-library"_s);
    if (!tool.isEmpty()) {
        m_librarySync.setProgram(tool);
        m_librarySync.setStandardOutputFile(QProcess::nullDevice());
        m_librarySync.start();
    }
    loadApps();
    return true;
}

// Alt+Tab and Print belong to the desktop. Borrow them while we run, and note who had them.
void Menu::addShortcut(const QString &name, const QString &text, const QKeySequence &keys, void (Menu::*slot)())
{
    auto *action = new QAction(text, this);
    action->setObjectName(name);
    action->setProperty("componentName", s_component);
    action->setProperty("componentDisplayName", u"Side menu"_s);
    connect(action, &QAction::triggered, this, slot);
    const QList<KGlobalShortcutInfo> owners = KGlobalAccel::globalShortcutsByKey(keys);
    for (const KGlobalShortcutInfo &owner : owners) {
        if (owner.componentUniqueName() != s_component) {
            QStringList all;
            for (const QKeySequence &key : owner.keys()) {
                all << key.toString(QKeySequence::PortableText);
            }
            savedShortcuts().writeEntry(owner.componentUniqueName() + u'/' + owner.uniqueName(),
                                        QStringList{owner.componentUniqueName(), owner.uniqueName(), owner.componentFriendlyName(), owner.friendlyName()} + all);
        }
    }
    savedShortcuts().sync();
    KGlobalAccel::stealShortcutSystemwide(keys);
    KGlobalAccel::self()->setShortcut(action, {keys}, KGlobalAccel::NoAutoloading);
}

void Menu::restoreShortcuts()
{
    KConfigGroup saved = savedShortcuts();
    const QStringList entries = saved.keyList();
    if (entries.isEmpty()) {
        return;
    }
    KGlobalAccel::self(); // teaches D-Bus how to send key lists
    const auto ask = [](const QString &method, const QVariantList &arguments) {
        auto message = QDBusMessage::createMethodCall(u"org.kde.kglobalaccel"_s, u"/kglobalaccel"_s, u"org.kde.KGlobalAccel"_s, method);
        message.setArguments(arguments);
        const QDBusMessage reply = QDBusConnection::sessionBus().call(message, QDBus::Block, 2000);
        if (reply.type() == QDBusMessage::ErrorMessage) {
            qWarning() << "Couldn't restore shortcuts:" << reply.errorMessage();
            return false;
        }
        return true;
    };
    // The keys have to be free before their owners can have them back.
    for (const QString &name : s_shortcuts) {
        if (!ask(u"unregister"_s, {s_component, name})) {
            return; // keep the note, so this can be tried again
        }
    }
    for (const QString &entry : entries) {
        const QStringList parts = saved.readEntry(entry, QStringList());
        if (parts.size() < 5) {
            continue;
        }
        QList<QKeySequence> keys;
        for (const QString &key : parts.mid(4)) {
            keys << QKeySequence(key, QKeySequence::PortableText);
        }
        ask(u"setForeignShortcutKeys"_s, {parts.mid(0, 4), QVariant::fromValue(keys)});
    }
    saved.deleteGroup();
    saved.sync();
}

void Menu::setPage(const QString &page)
{
    if (m_page != page) {
        m_page = page;
        if (page == "apps"_L1) {
            m_catalog->reset();
        }
        if (page == "apps"_L1 && m_librarySync.state() == QProcess::NotRunning && !m_librarySync.program().isEmpty()) {
            m_librarySync.start();
        }
        Q_EMIT pageChanged();
    }
}

void Menu::show(const QString &page)
{
    if (!m_visible) {
        m_apps->holdCurrent(true);
        m_apps->refreshBackground();
        m_backgroundTimer.start();
        m_sound->refresh();
        m_system->setActive(true);
        m_gamepad.takeOver();
        m_visible = true;
        m_firstPage = page;
        qInfo() << "Opened" << page << "over" << m_apps->currentKey();
        m_catalog->reset();
        setPage(page);
        Q_EMIT visibleChanged();
    } else {
        setPage(page);
    }
}

void Menu::close(bool backToApp)
{
    if (!m_visible) {
        return;
    }
    m_visible = false;
    if (!m_options.isEmpty()) {
        m_options.clear();
        Q_EMIT optionsChanged();
    }
    qInfo() << "Closed";
    m_backgroundTimer.stop();
    m_system->setActive(false);
    m_gamepad.giveBack();
    const QString app = m_apps->currentKey();
    Q_EMIT visibleChanged();
    if (backToApp && !app.isEmpty()) {
        m_apps->activate(app);
    }
    // Give the window manager a moment to hand the focus over before watching it again.
    QTimer::singleShot(250, this, [this] {
        if (!m_visible) {
            m_apps->holdCurrent(false);
        }
    });
}

void Menu::Home()
{
    const bool again = m_lastHome.isValid() && m_lastHome.elapsed() < DoublePressTime;
    m_lastHome.start();
    if (!m_visible) {
        show(u"menu"_s);
    } else if (again) {
        NextApp();
        m_lastHome.invalidate();
    } else {
        close();
    }
}

void Menu::Open(const QString &page)
{
    static const QStringList pages{u"menu"_s, u"sound"_s, u"apps"_s, u"power"_s};
    show(pages.contains(page) ? page : page == "library"_L1 ? u"apps"_s : u"menu"_s);
}

void Menu::Search(const QString &typed)
{
    if (!m_visible || m_page != "apps"_L1) {
        if (typed.trimmed().isEmpty()) {
            return;
        }
        show(u"apps"_s);
    }
    // Adding, not replacing: the next letters can arrive before the page is ready to take them itself.
    m_catalog->setSearch(m_catalog->search() + typed);
}

void Menu::NextApp()
{
    close(false);
    m_apps->switchBy(1);
}

void Menu::PreviousApp()
{
    close(false);
    m_apps->switchBy(-1);
}

void Menu::openApp(const QString &key)
{
    close(false);
    m_apps->activate(key);
}

void Menu::goHome()
{
    close(false);
    m_apps->showHome();
}

void Menu::openSettings(const QString &module)
{
    close(false);
    qInfo() << "Opening settings" << module;
    auto *job = new KIO::CommandLauncherJob(u"plasma-bigscreen-settings"_s, module.isEmpty() ? QStringList() : QStringList{u"-m"_s, module});
    job->setDesktopName(u"org.kde.plasma.bigscreen.settings"_s);
    job->start();
}

void Menu::Screenshot()
{
    takeScreenshot(this, [this] {
        const QString app = u"org.consolesession.screenshot"_s;
        m_apps->markAttention(app);
        m_notifications->Notify(u"Screenshot"_s, 0, QString(), u"Screenshot taken"_s, u"Open it from the menu to copy or save it."_s, {},
                                {{u"desktop-entry"_s, app}}, -1);
    });
}

QStringList Menu::Favourites() const
{
    return m_catalog->favouriteKeys();
}

void Menu::SetFavourite(const QString &app, bool on)
{
    if (!app.isEmpty() && m_catalog->isFavourite(app) != on) {
        m_catalog->toggleFavourite(app);
    }
}

QString Menu::OpenApps() const
{
    QJsonArray list;
    for (const AppEntry &app : m_apps->open()->entries()) {
        // An app without its own shortcut only has a picture, which can't be sent as a name.
        const QString icon = app.icon.typeId() == QMetaType::QString ? app.icon.toString() : app.icon.value<QIcon>().name();
        list << QJsonObject{{u"key"_s, app.key}, {u"name"_s, app.name}, {u"attention"_s, app.attention},
                            {u"icon"_s, icon.isEmpty() ? u"application-x-executable"_s : icon}};
    }
    return QString::fromUtf8(QJsonDocument(list).toJson(QJsonDocument::Compact));
}

void Menu::loadApps()
{
    // Bigscreen's own list of apps to leave off the home screen.
    const QStringList hidden = KSharedConfig::openConfig(u"applications-blocklistrc"_s)->group(u"Applications"_s).readEntry("blocklist", QStringList())
        + QStringList{u"plasma-bigscreen-swap-session"_s};
    const KService::List services = KService::allServices();
    QList<CatalogApp> apps;
    QSet<QString> seen;
    for (const KService::Ptr &service : services) {
        const QString key = service->storageId();
        if (!service->isApplication() || service->noDisplay() || !service->showInCurrentDesktop() || seen.contains(key)
            || hidden.contains(service->desktopEntryName())) {
            continue;
        }
        seen.insert(key);
        apps << CatalogApp{key, service->name(), service->icon(), service->categories(), QStringList{service->genericName()} + service->keywords()};
    }
    m_catalog->setApps(apps);
    refreshOptions();
    loadSettings();
}

void Menu::startApp(const QString &shortcut)
{
    if (shortcut.startsWith(":sum:"_L1)) {
        const QString answer = shortcut.mid(5);
        close(); // back to what you were doing, to paste it
        QGuiApplication::clipboard()->setText(answer);
        m_notifications->Notify(u"Calculator"_s, 0, u"accessories-calculator"_s, answer + u" copied"_s, {}, {}, {{u"transient"_s, true}}, -1);
        return;
    }
    if (shortcut.startsWith(":page:"_L1)) {
        openSettings(shortcut.mid(6));
        return;
    }
    close(false);
    if (shortcut.startsWith(":kde:"_L1)) {
        openSettingsLink(shortcut.mid(5));
    } else if (shortcut.startsWith(":file:"_L1)) {
        auto *job = new KIO::OpenUrlJob(QUrl::fromLocalFile(shortcut.mid(6)));
        job->setRunExecutables(false); // only ever opens it, even if it's a program
        job->start();
    } else {
        m_apps->activateOrLaunch(KService::serviceByStorageId(shortcut));
    }
}

void Menu::loadSettings()
{
    QList<FoundSetting> settings;
    const auto forTv = [](const KPluginMetaData &page) { return page.formFactors().contains("mediacenter"_L1); };
    for (const KPluginMetaData &page : KPluginMetaData::findPlugins(u"plasma/kcms/systemsettings"_s, forTv)) {
        settings << FoundSetting{u":page:"_s + page.pluginId(), page.name(), page.iconName(),
                                 page.description().split(u' ') + page.value(u"X-KDE-Keywords"_s).split(u',', Qt::SkipEmptyParts)};
    }
    for (const QVariant &value : settingsLinks()) {
        const QVariantMap link = value.toMap();
        settings << FoundSetting{u":kde:"_s + link.value(u"id"_s).toString(), link.value(u"name"_s).toString(), link.value(u"icon"_s).toString(),
                                 link.value(u"about"_s).toString().split(u' ')};
    }
    m_finder->setSettings(settings);
}

static KService::Ptr shortcutOf(const QString &app)
{
    const KService::Ptr found = KService::serviceByStorageId(app);
    return found ? found : Apps::service(app);
}

void Menu::Options(const QString &app)
{
    if (app.startsWith(u':')) {
        return; // a file or a setting
    }
    m_options = {{u"asked"_s, app}};
    refreshOptions();
    if (!m_visible && !m_options.isEmpty()) {
        show(u"options"_s);
    }
}

void Menu::refreshOptions()
{
    if (m_options.isEmpty()) {
        return;
    }
    const QString asked = m_options.value(u"asked"_s).toString();
    const KService::Ptr app = shortcutOf(asked);
    QVariantMap options{{u"asked"_s, asked}};
    const auto find = [&](AppListModel *model) {
        const QList<AppEntry> entries = model->entries();
        for (const AppEntry &entry : entries) {
            if (entry.key == asked || (app && (ProcessTable::sameApp(entry.key, app->storageId()) || ProcessTable::sameApp(entry.key, app->desktopEntryName())))) {
                options.insert(u"running"_s, entry.key);
                options.insert(u"name"_s, entry.name);
                options.insert(u"icon"_s, entry.icon);
                return true;
            }
        }
        return false;
    };
    const bool open = find(m_apps->open());
    if (!open && !find(m_apps->background()) && !app) {
        closeOptions(); // it closed, and it has no shortcut to open it with
        return;
    }
    options.insert(u"open"_s, open);
    if (app) {
        const QString key = app->storageId();
        const QStringList favourites = m_catalog->favouriteKeys();
        options.insert(u"key"_s, key);
        options.insert(u"name"_s, app->name());
        options.insert(u"icon"_s, app->icon());
        options.insert(u"favourite"_s, favourites.contains(key));
        options.insert(u"canMove"_s, favourites.contains(key) && m_catalog->favourites().size() > 1);
        // Apps from the app store, and Steam games. The rest are part of the system.
        options.insert(u"canUninstall"_s, !app->property<QString>(u"X-Flatpak"_s).isEmpty() || key.startsWith("console-library-steam-"_L1));
    }
    if (options != m_options) {
        m_options = options;
        Q_EMIT optionsChanged();
    }
}

void Menu::closeOptions()
{
    if (m_visible && m_page == "options"_L1) {
        close();
    } else if (!m_options.isEmpty()) {
        m_options.clear();
        Q_EMIT optionsChanged();
    }
}

void Menu::moveFavourite(int step)
{
    m_catalog->moveFavourite(m_options.value(u"key"_s).toString(), step);
}

void Menu::uninstall()
{
    const KService::Ptr app = shortcutOf(m_options.value(u"key"_s).toString());
    if (!app) {
        return;
    }
    const QString key = app->storageId(), name = app->name(), icon = app->icon();
    closeOptions();
    if (key.startsWith("console-library-steam-"_L1)) {
        // Steam asks before it removes anything.
        close(false);
        (new KIO::CommandLauncherJob(u"steam"_s, {u"steam://uninstall/"_s + key.mid(22).chopped(8)}))->start();
        return;
    }
    const bool mine = app->entryPath().startsWith(QDir::homePath()) || QFileInfo(app->entryPath()).canonicalFilePath().startsWith(QDir::homePath());
    qInfo() << "Uninstalling" << key;
    auto *process = new QProcess(this);
    const auto done = [this, process, key, name, icon](bool worked) {
        process->deleteLater();
        qInfo() << "Uninstalled" << key << worked << process->readAllStandardError();
        if (worked && m_catalog->isFavourite(key)) {
            m_catalog->toggleFavourite(key);
        }
        m_notifications->Notify(name, 0, icon, worked ? name + u" was uninstalled"_s : u"Couldn't uninstall "_s + name,
                                worked ? QString() : u"Try again from the app store."_s, {}, {{u"transient"_s, true}}, -1);
    };
    connect(process, &QProcess::finished, this, [done](int code, QProcess::ExitStatus status) { done(status == QProcess::NormalExit && code == 0); });
    connect(process, &QProcess::errorOccurred, this, [done](QProcess::ProcessError error) {
        if (error == QProcess::FailedToStart) {
            done(false);
        }
    });
    process->start(u"flatpak"_s, {u"uninstall"_s, u"--noninteractive"_s, u"-y"_s, mine ? u"--user"_s : u"--system"_s, app->property<QString>(u"X-Flatpak"_s)});
}

void Menu::askForKeyboard()
{
    QTimer::singleShot(100, m_keyboards, &Keyboards::open);
}

void Menu::openKeyboard()
{
    close();
    // The app has to be selected again before it can take any typing.
    QTimer::singleShot(500, m_keyboards, &Keyboards::open);
}

void Menu::handlePad(GamepadMapper::Action action)
{
    if (action == GamepadMapper::Home) {
        Home();
        return;
    }
    static const QHash<int, int> keys{{GamepadMapper::Up, Qt::Key_Up}, {GamepadMapper::Down, Qt::Key_Down}, {GamepadMapper::Left, Qt::Key_Left},
                                      {GamepadMapper::Right, Qt::Key_Right}, {GamepadMapper::Accept, Qt::Key_Return}, {GamepadMapper::Back, Qt::Key_Escape},
                                      {GamepadMapper::Pin, Qt::Key_Menu}, {GamepadMapper::Search, Qt::Key_Search},
                                      {GamepadMapper::PreviousTab, Qt::Key_PageUp}, {GamepadMapper::NextTab, Qt::Key_PageDown}};
    if (m_window && m_visible) {
        const int key = keys.value(action);
        QCoreApplication::postEvent(m_window, new QKeyEvent(QEvent::KeyPress, key, Qt::NoModifier));
        QCoreApplication::postEvent(m_window, new QKeyEvent(QEvent::KeyRelease, key, Qt::NoModifier));
    }
}

QString Menu::RecentNotifications() const
{
    return m_notifications->recentJson();
}

QString Menu::NotificationSettings() const
{
    return m_notifications->settingsJson();
}

bool Menu::SetNotificationSetting(const QString &name, bool on)
{
    return m_notifications->setSetting(name, on);
}
