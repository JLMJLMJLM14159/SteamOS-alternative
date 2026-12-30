// SPDX-License-Identifier: GPL-2.0-or-later
// Sleep & Lock. These are KDE's own settings, with KDE's own defaults.
#include "common.h"

enum Action { Nothing = 0, Sleep = 1 };

class ConsolePower : public Page
{
    Q_OBJECT
    Q_PROPERTY(bool stayAwake READ stayAwake WRITE setStayAwake NOTIFY changed)
    Q_PROPERTY(int lidAction READ lidAction WRITE setLidAction NOTIFY changed)
    Q_PROPERTY(int powerButton READ powerButton WRITE setPowerButton NOTIFY changed)
    Q_PROPERTY(int lockAfter READ lockAfter WRITE setLockAfter NOTIFY changed)
    Q_PROPERTY(bool lockOnWake READ lockOnWake WRITE setLockOnWake NOTIFY changed)
public:
    using Page::Page;

    // Bigscreen stops the computer sleeping by itself unless this is off.
    bool stayAwake() const { return config(u"plasmabigscreenrc"_s, {u"General"_s}).readEntry("pmInhibitionEnabled", true); }
    void setStayAwake(bool on)
    {
        save(u"plasmabigscreenrc"_s, {u"General"_s}, "pmInhibitionEnabled", on);
        Q_EMIT changed();
    }

    // Minutes, or 0 for never. power is "AC" or "Battery".
    Q_INVOKABLE int screenOff(const QString &power) const
    {
        const auto group = config(s_file, {power, u"Display"_s});
        return group.readEntry("TurnOffDisplayWhenIdle", true) ? group.readEntry("TurnOffDisplayIdleTimeoutSec", power == "AC"_L1 ? 600 : 300) / 60 : 0;
    }
    Q_INVOKABLE void setScreenOff(const QString &power, int minutes)
    {
        const QStringList groups{power, u"Display"_s};
        save(s_file, groups, "TurnOffDisplayWhenIdle", minutes > 0);
        if (minutes > 0) {
            save(s_file, groups, "TurnOffDisplayIdleTimeoutSec", minutes * 60);
        }
        apply();
    }
    Q_INVOKABLE int sleepAfter(const QString &power) const
    {
        const auto group = config(s_file, {power, u"SuspendAndShutdown"_s});
        return group.readEntry("AutoSuspendAction", int(Sleep)) == Nothing ? 0 : group.readEntry("AutoSuspendIdleTimeoutSec", power == "AC"_L1 ? 900 : 600) / 60;
    }
    Q_INVOKABLE void setSleepAfter(const QString &power, int minutes)
    {
        const QStringList groups{power, u"SuspendAndShutdown"_s};
        save(s_file, groups, "AutoSuspendAction", int(minutes > 0 ? Sleep : Nothing));
        if (minutes > 0) {
            save(s_file, groups, "AutoSuspendIdleTimeoutSec", minutes * 60);
        }
        apply();
    }

    int lidAction() const { return config(s_file, {u"AC"_s, u"SuspendAndShutdown"_s}).readEntry("LidAction", int(Sleep)); }
    void setLidAction(int action) { saveAll("LidAction", action); }
    int powerButton() const { return config(s_file, {u"AC"_s, u"SuspendAndShutdown"_s}).readEntry("PowerButtonAction", 16); }
    void setPowerButton(int action) { saveAll("PowerButtonAction", action); }

    int lockAfter() const
    {
        const auto group = config(u"kscreenlockerrc"_s, {u"Daemon"_s});
        return group.readEntry("Autolock", true) ? qRound(group.readEntry("Timeout", 5.0)) : 0;
    }
    void setLockAfter(int minutes)
    {
        save(u"kscreenlockerrc"_s, {u"Daemon"_s}, "Autolock", minutes > 0);
        if (minutes > 0) {
            save(u"kscreenlockerrc"_s, {u"Daemon"_s}, "Timeout", minutes);
        }
        applyLock();
    }
    bool lockOnWake() const { return config(u"kscreenlockerrc"_s, {u"Daemon"_s}).readEntry("LockOnResume", true); }
    void setLockOnWake(bool on)
    {
        save(u"kscreenlockerrc"_s, {u"Daemon"_s}, "LockOnResume", on);
        applyLock();
    }

Q_SIGNALS:
    void changed();

private:
    void saveAll(const char *key, int action)
    {
        for (const QString &power : {u"AC"_s, u"Battery"_s, u"LowBattery"_s}) {
            save(s_file, {power, u"SuspendAndShutdown"_s}, key, action);
        }
        apply();
    }
    void apply()
    {
        tell(u"org.kde.Solid.PowerManagement"_s, u"/org/kde/Solid/PowerManagement"_s, u"org.kde.Solid.PowerManagement"_s, u"refreshStatus"_s);
        Q_EMIT changed();
    }
    void applyLock()
    {
        tell(u"org.kde.screensaver"_s, u"/ScreenSaver"_s, u"org.kde.screensaver"_s, u"configure"_s);
        Q_EMIT changed();
    }
    static inline const QString s_file = u"powerdevilrc"_s;
};

K_PLUGIN_CLASS_WITH_JSON(ConsolePower, "kcm_console_power.json")

#include "power.moc"
