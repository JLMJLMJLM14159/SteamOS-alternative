// SPDX-License-Identifier: GPL-2.0-or-later
#include "system.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDBusArgument>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QDir>
#include <QFile>
#include <QLocale>
#include <QStorageInfo>

#include <fcntl.h>
#include <linux/rfkill.h>
#include <unistd.h>

#include <memory>

using namespace Qt::StringLiterals;

static void readAll(QObject *owner, const QDBusConnection &bus, const QString &service, const QString &path, const QString &interface,
                    std::function<void(const QVariantMap &)> done)
{
    auto message = QDBusMessage::createMethodCall(service, path, u"org.freedesktop.DBus.Properties"_s, u"GetAll"_s);
    message << interface;
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message, 2000), owner);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, owner, [watcher, done = std::move(done)] {
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        watcher->deleteLater();
        done(reply.isError() ? QVariantMap() : reply.value());
    });
}

static void send(const QDBusConnection &bus, const QString &service, const QString &path, const QString &interface, const QString &method,
                 const QVariantList &arguments = {})
{
    auto message = QDBusMessage::createMethodCall(service, path, interface, method);
    message.setArguments(arguments);
    bus.call(message, QDBus::NoBlock);
}

System::System(QObject *parent)
    : QObject(parent)
{
    m_timer.setInterval(2000);
    connect(&m_timer, &QTimer::timeout, this, &System::refresh);
    refresh();
}

void System::setActive(bool active)
{
    if (active) {
        refresh();
        m_timer.start();
    } else {
        m_timer.stop();
    }
}

void System::refresh()
{
    const QDBusConnection system = QDBusConnection::systemBus();
    readAll(this, system, u"org.freedesktop.UPower"_s, u"/org/freedesktop/UPower/devices/DisplayDevice"_s, u"org.freedesktop.UPower.Device"_s,
            [this](const QVariantMap &info) {
                const bool present = info.value(u"IsPresent"_s).toBool() && info.value(u"Type"_s).toUInt() == 2;
                m_battery = present ? qRound(info.value(u"Percentage"_s).toDouble()) : -1;
                const uint state = info.value(u"State"_s).toUInt();
                m_charging = state == 1 || state == 4;
                Q_EMIT changed();
            });
    readAll(this, system, u"org.freedesktop.NetworkManager"_s, u"/org/freedesktop/NetworkManager"_s, u"org.freedesktop.NetworkManager"_s,
            [this](const QVariantMap &info) {
                const QString type = info.value(u"PrimaryConnectionType"_s).toString();
                m_network = info.isEmpty() ? QString() : info.value(u"State"_s).toUInt() < 50 ? u"offline"_s : type.contains("wireless"_L1) ? u"wifi"_s : u"wired"_s;
                static const QDir cards(u"/sys/class/ieee80211"_s);
                const bool usable = info.value(u"WirelessHardwareEnabled"_s).toBool() && !cards.entryList(QDir::Dirs | QDir::NoDotAndDotDot).isEmpty();
                m_wifi = usable ? info.value(u"WirelessEnabled"_s).toInt() : -1;
                Q_EMIT changed();
            });
    auto *hibernate = new QDBusPendingCallWatcher(
        system.asyncCall(QDBusMessage::createMethodCall(u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"CanHibernate"_s), 2000), this);
    connect(hibernate, &QDBusPendingCallWatcher::finished, this, [this, hibernate] {
        const QDBusPendingReply<QString> reply = *hibernate;
        hibernate->deleteLater();
        // "challenge" means it works after asking for a password.
        m_canHibernate = !reply.isError() && (reply.value() == "yes"_L1 || reply.value() == "challenge"_L1);
        Q_EMIT changed();
    });
    refreshBluetooth();
    refreshStorage();
    refreshBrightness();
    refreshMusic();
}

void System::refreshBluetooth()
{
    const QStringList adapters = QDir(u"/sys/class/bluetooth"_s).entryList({u"hci?"_s, u"hci??"_s});
    if (adapters.isEmpty()) {
        m_bluetooth = -1;
        return;
    }
    m_adapter = u"/org/bluez/"_s + adapters.first();
    readAll(this, QDBusConnection::systemBus(), u"org.bluez"_s, m_adapter, u"org.bluez.Adapter1"_s, [this](const QVariantMap &info) {
        m_bluetooth = info.value(u"Powered"_s).toBool();
        Q_EMIT changed();
    });
}

void System::refreshStorage()
{
    const QStorageInfo home(QDir::homePath());
    const qint64 free = home.bytesAvailable();
    m_freeSpace = home.isValid() ? QLocale().formattedDataSize(free, free < 10'000'000'000 ? 1 : 0, QLocale::DataSizeSIFormat) : QString();
    m_spaceLow = home.isValid() && (free < 10'000'000'000 || free < home.bytesTotal() / 20);
    m_updateReady = QFile::exists(u"/run/ostree/staged-deployment"_s); // waiting for a restart
    Q_EMIT changed();
}

void System::toggleWifi()
{
    m_wifi = m_wifi == 1 ? 0 : 1;
    send(QDBusConnection::systemBus(), u"org.freedesktop.NetworkManager"_s, u"/org/freedesktop/NetworkManager"_s, u"org.freedesktop.DBus.Properties"_s, u"Set"_s,
         {u"org.freedesktop.NetworkManager"_s, u"WirelessEnabled"_s, QVariant::fromValue(QDBusVariant(m_wifi == 1))});
    Q_EMIT changed();
}

void System::toggleBluetooth()
{
    const bool on = m_bluetooth != 1;
    m_bluetooth = on;
    int wait = 0;
    // It can also be blocked, such as by flight mode. BlueZ can't switch it on until that's lifted.
    if (const int fd = on ? open("/dev/rfkill", O_WRONLY | O_CLOEXEC) : -1; fd >= 0) {
        rfkill_event event = {};
        event.type = RFKILL_TYPE_BLUETOOTH;
        event.op = RFKILL_OP_CHANGE_ALL;
        [[maybe_unused]] const ssize_t written = write(fd, &event, RFKILL_EVENT_SIZE_V1);
        close(fd);
        wait = 500;
    }
    QTimer::singleShot(wait, this, [this, on] {
        send(QDBusConnection::systemBus(), u"org.bluez"_s, m_adapter, u"org.freedesktop.DBus.Properties"_s, u"Set"_s,
             {u"org.bluez.Adapter1"_s, u"Powered"_s, QVariant::fromValue(QDBusVariant(on))});
    });
    Q_EMIT changed();
}

static KConfigGroup nightColour()
{
    return KSharedConfig::openConfig(u"kwinrc"_s)->group(u"NightColor"_s);
}

bool System::nightLight() const
{
    return nightColour().readEntry("Active", false);
}

bool System::nightLightWaits() const
{
    return nightLight() && nightColour().readEntry("Mode", u"DarkLight"_s) != "Constant"_L1;
}

void System::toggleNightLight()
{
    KConfigGroup group = nightColour();
    group.writeEntry("Active", !nightLight(), KConfigGroup::Notify);
    group.sync();
    Q_EMIT changed();
}

void System::refreshBrightness()
{
    const QDBusConnection bus = QDBusConnection::sessionBus();
    const QString service = u"org.kde.ScreenBrightness"_s;
    readAll(this, bus, service, u"/org/kde/ScreenBrightness"_s, service, [this, bus, service](const QVariantMap &info) {
        const QStringList displays = info.value(u"DisplaysDBusNames"_s).toStringList();
        if (displays.isEmpty()) {
            m_brightness = -1;
            Q_EMIT changed();
            return;
        }
        const QString path = u"/org/kde/ScreenBrightness/"_s + displays.first();
        readAll(this, bus, service, path, service + u".Display"_s, [this, path](const QVariantMap &display) {
            m_display = path;
            m_brightnessMax = display.value(u"MaxBrightness"_s).toInt();
            m_brightness = m_brightnessMax > 0 ? qRound(display.value(u"Brightness"_s).toInt() * 100.0 / m_brightnessMax) : -1;
            Q_EMIT changed();
        });
    });
}

void System::setBrightness(int percent)
{
    if (m_brightnessMax <= 0) {
        return;
    }
    m_brightness = qBound(1, percent, 100); // never fully dark
    constexpr uint noPopup = 1;
    send(QDBusConnection::sessionBus(), u"org.kde.ScreenBrightness"_s, m_display, u"org.kde.ScreenBrightness.Display"_s, u"SetBrightness"_s,
         {qMax(1, qRound(m_brightness * m_brightnessMax / 100.0)), noPopup});
    Q_EMIT changed();
}

void System::refreshMusic()
{
    const QDBusConnection bus = QDBusConnection::sessionBus();
    auto message = QDBusMessage::createMethodCall(u"org.freedesktop.DBus"_s, u"/"_s, u"org.freedesktop.DBus"_s, u"ListNames"_s);
    auto *watcher = new QDBusPendingCallWatcher(bus.asyncCall(message, 2000), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher, bus] {
        watcher->deleteLater();
        const QDBusPendingReply<QStringList> reply = *watcher;
        QStringList players = reply.isError() ? QStringList() : reply.value().filter(u"org.mpris.MediaPlayer2."_s);
        players.sort();
        if (players.isEmpty()) {
            m_music.clear();
            Q_EMIT changed();
            return;
        }
        // Ask every player, then prefer one that is playing, then the one already shown.
        auto best = std::make_shared<std::pair<int, QVariantMap>>(0, QVariantMap());
        auto waiting = std::make_shared<int>(int(players.size()));
        for (const QString &player : std::as_const(players)) {
            readAll(this, bus, player, u"/org/mpris/MediaPlayer2"_s, u"org.mpris.MediaPlayer2.Player"_s, [this, player, best, waiting](const QVariantMap &info) {
                const QVariantMap track = qdbus_cast<QVariantMap>(info.value(u"Metadata"_s));
                const QString title = track.value(u"xesam:title"_s).toString();
                const QString status = info.value(u"PlaybackStatus"_s).toString();
                const int score = status == "Playing"_L1 ? 3 : m_music.value(u"service"_s) == player ? 2 : 1;
                if (!title.isEmpty() && status != "Stopped"_L1 && info.value(u"CanControl"_s, true).toBool() && score > best->first) {
                    const QString artist = track.value(u"xesam:artist"_s).toStringList().join(u", "_s);
                    *best = {score, {{u"service"_s, player}, {u"title"_s, title}, {u"artist"_s, artist}, {u"playing"_s, status == "Playing"_L1}}};
                }
                if (--*waiting == 0) {
                    m_music = best->second;
                    Q_EMIT changed();
                }
            });
        }
    });
}

void System::musicAction(const QString &action)
{
    static const QStringList allowed{u"Previous"_s, u"PlayPause"_s, u"Next"_s};
    if (!m_music.isEmpty() && allowed.contains(action)) {
        send(QDBusConnection::sessionBus(), m_music.value(u"service"_s).toString(), u"/org/mpris/MediaPlayer2"_s, u"org.mpris.MediaPlayer2.Player"_s, action);
        QTimer::singleShot(250, this, &System::refreshMusic);
    }
}

void System::sleep()
{
    send(QDBusConnection::systemBus(), u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"Suspend"_s, {true});
}

void System::hibernate()
{
    send(QDBusConnection::systemBus(), u"org.freedesktop.login1"_s, u"/org/freedesktop/login1"_s, u"org.freedesktop.login1.Manager"_s, u"Hibernate"_s, {true});
}

static void endSession(const QString &method)
{
    send(QDBusConnection::sessionBus(), u"org.kde.Shutdown"_s, u"/Shutdown"_s, u"org.kde.Shutdown"_s, method);
}

void System::restart()
{
    endSession(u"logoutAndReboot"_s);
}

void System::shutDown()
{
    endSession(u"logoutAndShutdown"_s);
}

void System::logOut()
{
    endSession(u"logout"_s);
}
