// SPDX-License-Identifier: GPL-2.0-or-later
// Battery, network, brightness, power and music controls.
#pragma once

#include <QObject>
#include <QTimer>
#include <QVariantMap>

class System : public QObject
{
    Q_OBJECT
    Q_PROPERTY(int battery READ battery NOTIFY changed)
    Q_PROPERTY(bool charging READ charging NOTIFY changed)
    Q_PROPERTY(QString network READ network NOTIFY changed)
    Q_PROPERTY(int brightness READ brightness WRITE setBrightness NOTIFY changed)
    Q_PROPERTY(bool canHibernate READ canHibernate NOTIFY changed)
    Q_PROPERTY(QVariantMap music READ music NOTIFY changed)
    // 1 on, 0 off, -1 when the computer doesn't have it
    Q_PROPERTY(int wifi READ wifi NOTIFY changed)
    Q_PROPERTY(int bluetooth READ bluetooth NOTIFY changed)
    Q_PROPERTY(bool nightLight READ nightLight NOTIFY changed)
    Q_PROPERTY(bool nightLightWaits READ nightLightWaits NOTIFY changed)
    Q_PROPERTY(QString freeSpace READ freeSpace NOTIFY changed)
    Q_PROPERTY(bool spaceLow READ spaceLow NOTIFY changed)
    Q_PROPERTY(bool updateReady READ updateReady NOTIFY changed)
public:
    explicit System(QObject *parent = nullptr);

    int battery() const { return m_battery; } // -1 without one
    bool charging() const { return m_charging; }
    QString network() const { return m_network; } // "wifi", "wired", "offline" or empty if unknown
    int brightness() const { return m_brightness; } // -1 when the screen can't change it
    void setBrightness(int percent);
    bool canHibernate() const { return m_canHibernate; }
    QVariantMap music() const { return m_music; } // empty when nothing can be controlled

    int wifi() const { return m_wifi; }
    int bluetooth() const { return m_bluetooth; }
    bool nightLight() const;
    bool nightLightWaits() const; // on, but only from sunset to sunrise
    QString freeSpace() const { return m_freeSpace; }
    bool spaceLow() const { return m_spaceLow; }
    bool updateReady() const { return m_updateReady; }

    void setActive(bool active); // only keeps up to date while the menu is open

    Q_INVOKABLE void musicAction(const QString &action); // Previous, PlayPause or Next
    Q_INVOKABLE void toggleWifi();
    Q_INVOKABLE void toggleBluetooth();
    Q_INVOKABLE void toggleNightLight();
    Q_INVOKABLE void sleep();
    Q_INVOKABLE void hibernate();
    Q_INVOKABLE void restart();
    Q_INVOKABLE void shutDown();
    Q_INVOKABLE void logOut();

Q_SIGNALS:
    void changed();

private:
    void refresh();
    void refreshBrightness();
    void refreshMusic();
    void refreshBluetooth();
    void refreshStorage();

    QTimer m_timer;
    int m_battery = -1;
    bool m_charging = false;
    QString m_network;
    int m_wifi = -1;
    int m_bluetooth = -1;
    QString m_adapter;
    QString m_freeSpace;
    bool m_spaceLow = false;
    bool m_updateReady = false;
    bool m_canHibernate = false;
    int m_brightness = -1;
    int m_brightnessMax = 0;
    QString m_display;
    QVariantMap m_music;
};
