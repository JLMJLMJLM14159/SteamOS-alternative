// SPDX-License-Identifier: GPL-2.0-or-later
// The menu's brain: opens, closes, reacts to Home and offers its commands to other programs.
#pragma once

#include "gamepad.h"

#include <QElapsedTimer>
#include <QObject>
#include <QProcess>
#include <QTimer>
#include <QVariantMap>

class Apps;
class Catalog;
class Finder;
class Keyboards;
class Notifications;
class QAction;
class QWindow;
class Sound;
class System;

class Menu : public QObject
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.consolesession.Menu")
    Q_PROPERTY(bool visible READ isVisible NOTIFY visibleChanged)
    Q_PROPERTY(QString page READ page WRITE setPage NOTIFY pageChanged)
    Q_PROPERTY(QString firstPage READ firstPage NOTIFY visibleChanged)
    Q_PROPERTY(QVariantMap options READ options NOTIFY optionsChanged)
public:
    Menu(Apps *apps, Notifications *notifications, Sound *sound, System *system, Catalog *catalog, Keyboards *keyboards, QObject *parent = nullptr);
    ~Menu() override;

    bool start();
    void setWindow(QWindow *window) { m_window = window; }
    bool isVisible() const { return m_visible; }
    QString page() const { return m_page; }
    void setPage(const QString &page);
    QString firstPage() const { return m_firstPage; } // the one it opened on, so Back can close it again

    static void restoreShortcuts();

    Q_INVOKABLE void close(bool backToApp = true);
    Q_INVOKABLE void openApp(const QString &key);
    Q_INVOKABLE void startApp(const QString &shortcut); // or switches to it, if it is open. Also opens other search results
    QVariantMap options() const { return m_options; } // the app whose options are showing, or empty
    Q_INVOKABLE void closeOptions();
    Q_INVOKABLE void moveFavourite(int step);
    Q_INVOKABLE void uninstall();
    Q_INVOKABLE void openKeyboard(); // for the app behind the menu
    Q_INVOKABLE void askForKeyboard(); // for the menu itself
    Q_INVOKABLE void goHome();
    Q_INVOKABLE void openSettings(const QString &module = {});

public Q_SLOTS:
    Q_SCRIPTABLE void Home(); // the Home button: open, close, or next app when pressed twice
    Q_SCRIPTABLE void Open(const QString &page);
    Q_SCRIPTABLE void Search(const QString &typed); // opens the Apps page if needed, and adds to what's in its search box
    Q_SCRIPTABLE void Options(const QString &app); // what you can do with an app: close it, uninstall it and so on
    Q_SCRIPTABLE void NextApp();
    Q_SCRIPTABLE void PreviousApp();
    Q_SCRIPTABLE void Screenshot();
    Q_SCRIPTABLE QString RecentNotifications() const;
    Q_SCRIPTABLE QString NotificationSettings() const;
    Q_SCRIPTABLE bool SetNotificationSetting(const QString &name, bool on);
    Q_SCRIPTABLE QStringList Favourites() const; // the home screen shows the same ones
    Q_SCRIPTABLE void SetFavourite(const QString &app, bool on);
    Q_SCRIPTABLE QString OpenApps() const; // for the home screen's "Open now" row
    Q_SCRIPTABLE void SwitchTo(const QString &key) { openApp(key); }

Q_SIGNALS:
    void visibleChanged();
    void pageChanged();
    void optionsChanged();
    Q_SCRIPTABLE void FavouritesChanged(const QStringList &apps);
    Q_SCRIPTABLE void OpenAppsChanged(const QString &apps);

private:
    void show(const QString &page);
    void loadApps();
    void loadSettings();
    void refreshOptions();
    void handlePad(GamepadMapper::Action action);
    void addShortcut(const QString &name, const QString &text, const QKeySequence &keys, void (Menu::*slot)());

    Apps *m_apps;
    Notifications *m_notifications;
    Sound *m_sound;
    System *m_system;
    Catalog *m_catalog;
    Finder *m_finder;
    Keyboards *m_keyboards;
    Gamepad m_gamepad;
    QProcess m_librarySync;
    QTimer m_backgroundTimer;
    QElapsedTimer m_lastHome;
    QWindow *m_window = nullptr;
    QString m_page = QStringLiteral("menu");
    QString m_firstPage;
    QString m_openApps;
    QVariantMap m_options;
    QTimer m_openAppsTimer;
    bool m_visible = false;
};
