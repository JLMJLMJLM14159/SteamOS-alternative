// SPDX-License-Identifier: GPL-2.0-or-later
// The menu's brain: opens, closes, reacts to Home and offers its commands to other programs.
#pragma once

#include "applistmodel.h"
#include "gamepad.h"

#include <QElapsedTimer>
#include <QObject>
#include <QProcess>

class Apps;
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
    Q_PROPERTY(AppListModel *games READ games CONSTANT)
public:
    Menu(Apps *apps, Notifications *notifications, Sound *sound, System *system, QObject *parent = nullptr);
    ~Menu() override;

    bool start();
    void setWindow(QWindow *window) { m_window = window; }
    bool isVisible() const { return m_visible; }
    QString page() const { return m_page; }
    void setPage(const QString &page);
    AppListModel *games() { return &m_games; }

    static void restoreShortcuts();

    Q_INVOKABLE void close(bool backToApp = true);
    Q_INVOKABLE void openApp(const QString &key);
    Q_INVOKABLE void playGame(const QString &key);
    Q_INVOKABLE void goHome();
    Q_INVOKABLE void openSettings(const QString &module = {});

public Q_SLOTS:
    Q_SCRIPTABLE void Home(); // the Home button: open, close, or next app when pressed twice
    Q_SCRIPTABLE void Open(const QString &page);
    Q_SCRIPTABLE void NextApp();
    Q_SCRIPTABLE void PreviousApp();
    Q_SCRIPTABLE void Screenshot();
    Q_SCRIPTABLE QString RecentNotifications() const;
    Q_SCRIPTABLE QString NotificationSettings() const;
    Q_SCRIPTABLE bool SetNotificationSetting(const QString &name, bool on);

Q_SIGNALS:
    void visibleChanged();
    void pageChanged();

private:
    void show(const QString &page);
    void loadGames();
    void handlePad(GamepadMapper::Action action);
    void addShortcut(const QString &name, const QString &text, const QKeySequence &keys, void (Menu::*slot)());

    Apps *m_apps;
    Notifications *m_notifications;
    Sound *m_sound;
    System *m_system;
    Gamepad m_gamepad;
    AppListModel m_games;
    QProcess m_librarySync;
    QTimer m_backgroundTimer;
    QElapsedTimer m_lastHome;
    QWindow *m_window = nullptr;
    QString m_page = QStringLiteral("menu");
    bool m_visible = false;
};
