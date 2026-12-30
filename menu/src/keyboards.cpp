// SPDX-License-Identifier: GPL-2.0-or-later
#include "keyboards.h"

#include "keyboardfinder.h"

#include <KConfigGroup>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusVariant>
#include <QFile>

using namespace Qt::StringLiterals;

static const QString s_kwin = u"org.kde.KWin"_s;
static const QString s_path = u"/VirtualKeyboard"_s;
static const QString s_interface = u"org.kde.kwin.VirtualKeyboard"_s;

constexpr int s_never = 0, s_whenTyping = 2;

static QString read(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? QString::fromUtf8(file.readAll()) : QString();
}

static void set(const QString &property, const QVariant &value)
{
    auto message = QDBusMessage::createMethodCall(s_kwin, s_path, u"org.freedesktop.DBus.Properties"_s, u"Set"_s);
    message << s_interface << property << QVariant::fromValue(QDBusVariant(value));
    QDBusConnection::sessionBus().call(message, QDBus::NoBlock);
}

Keyboards::Keyboards(QObject *parent)
    : QObject(parent)
{
    // One keyboard makes several changes at once, so wait for them to finish.
    m_soon.setSingleShot(true);
    m_soon.setInterval(500);
    connect(&m_soon, &QTimer::timeout, this, &Keyboards::apply);
    m_byHand.setInterval(2000);
    connect(&m_byHand, &QTimer::timeout, this, &Keyboards::checkPutAway);
    connect(&m_devices, &QFileSystemWatcher::directoryChanged, &m_soon, qOverload<>(&QTimer::start));
}

void Keyboards::start()
{
    m_devices.addPath(u"/dev/input"_s);
    m_settings = KConfigWatcher::create(KSharedConfig::openConfig(u"console-sessionrc"_s));
    connect(m_settings.get(), &KConfigWatcher::configChanged, this, &Keyboards::apply);
    apply();
}

void Keyboards::apply()
{
    const QString choice = m_settings->config()->group(u"General"_s).readEntry("OnScreenKeyboard", u"auto"_s);
    const int chassis = read(u"/sys/class/dmi/id/chassis_type"_s).trimmed().toInt();
    const bool handheld = chassis == 11 || chassis == 30; // handheld or tablet
    const bool show = choice == "always"_L1 || (choice != "never"_L1 && !hasRealKeyboard(read(u"/proc/bus/input/devices"_s), handheld));
    m_byHand.stop();
    set(u"mode"_s, show ? s_whenTyping : s_never);
    qInfo() << "On-screen keyboard:" << (show ? "opens when you type" : "stays hidden");
}

void Keyboards::open()
{
    // KWin won't open it while it's set to stay hidden, so allow it until it's put away again.
    set(u"mode"_s, s_whenTyping);
    set(u"active"_s, false);
    QDBusConnection::sessionBus().call(QDBusMessage::createMethodCall(s_kwin, s_path, s_interface, u"forceActivate"_s), QDBus::NoBlock);
    m_byHand.start();
}

void Keyboards::checkPutAway()
{
    auto message = QDBusMessage::createMethodCall(s_kwin, s_path, u"org.freedesktop.DBus.Properties"_s, u"Get"_s);
    message << s_interface << u"visible"_s;
    auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
    connect(watcher, &QDBusPendingCallWatcher::finished, this, [this, watcher] {
        watcher->deleteLater();
        const QDBusPendingReply<QDBusVariant> reply = *watcher;
        if (m_byHand.isActive() && (reply.isError() || !reply.value().variant().toBool())) {
            apply();
        }
    });
}
