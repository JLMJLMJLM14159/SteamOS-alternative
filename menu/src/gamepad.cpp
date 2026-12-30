// SPDX-License-Identifier: GPL-2.0-or-later
#include "gamepad.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusVariant>
#include <QDebug>
#include <QDir>
#include <QSocketNotifier>

#include <algorithm>
#include <fcntl.h>
#include <sys/ioctl.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

static const QString s_service = u"org.kde.plasma.bigscreen.inputhandler"_s;
static const QString s_path = u"/InputHandler"_s;

template<size_t N>
static bool hasBit(const unsigned char (&bits)[N], int bit)
{
    return bits[bit / 8] & (1 << (bit % 8));
}

Gamepad::Pad::~Pad()
{
    notifier.reset();
    if (fd >= 0) {
        close(fd); // also ends the grab
    }
}

Gamepad::Gamepad(QObject *parent)
    : QObject(parent)
{
    m_tick.setInterval(15);
    connect(&m_tick, &QTimer::timeout, this, &Gamepad::tick);
    connect(&m_repeat, &QTimer::timeout, this, [this] {
        for (const auto &pad : m_pads) {
            if (const auto held = pad->mapper.heldDirection(); held && pad->grabbed && m_wanted) {
                m_repeat.setInterval(90);
                Q_EMIT action(*held);
                return;
            }
        }
        m_repeat.stop();
    });
}

Gamepad::~Gamepad()
{
    if (!m_pads.empty()) {
        setBigscreenSuppressed(false);
    }
}

void Gamepad::openPads()
{
    const QDir folder(u"/dev/input"_s);
    const QStringList names = folder.entryList({u"event*"_s}, QDir::System);
    for (const QString &name : names) {
        const int fd = open(qPrintable(folder.filePath(name)), O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) {
            continue; // only controllers are open to normal users
        }
        auto pad = std::make_unique<Pad>();
        pad->fd = fd;
        unsigned char keys[KEY_MAX / 8 + 1] = {}, axes[ABS_MAX / 8 + 1] = {}, down[KEY_MAX / 8 + 1] = {};
        ioctl(fd, EVIOCGBIT(EV_KEY, sizeof keys), keys);
        ioctl(fd, EVIOCGBIT(EV_ABS, sizeof axes), axes);
        if (!hasBit(keys, BTN_SOUTH) || (!hasBit(axes, ABS_X) && !hasBit(keys, BTN_DPAD_UP))) {
            continue;
        }
        input_id id = {};
        ioctl(fd, EVIOCGID, &id);
        constexpr int sony = 0x054c;
        pad->mapper.setNorthOnTop(id.vendor == sony);
        ioctl(fd, EVIOCGKEY(sizeof down), down);
        for (int code = BTN_MISC; code <= BTN_DPAD_RIGHT; ++code) {
            if (hasBit(down, code)) {
                pad->mapper.setPressed(code, true);
            }
        }
        for (const int axis : {ABS_X, ABS_Y, ABS_HAT0X, ABS_HAT0Y}) {
            input_absinfo info = {};
            if (hasBit(axes, axis) && ioctl(fd, EVIOCGABS(axis), &info) >= 0) {
                pad->mapper.setAxisRange(axis, info.minimum, info.maximum);
                input_event now = {};
                now.type = EV_ABS;
                now.code = axis;
                now.value = info.value;
                pad->mapper.handle(now);
            }
        }
        Pad *raw = pad.get();
        pad->notifier = std::make_unique<QSocketNotifier>(fd, QSocketNotifier::Read);
        connect(pad->notifier.get(), &QSocketNotifier::activated, this, [this, raw] {
            readPad(raw);
        });
        m_pads.push_back(std::move(pad));
    }
}

void Gamepad::takeOver()
{
    m_wanted = true;
    m_since.start();
    if (m_pads.empty()) {
        openPads();
        if (m_pads.empty()) {
            return;
        }
        // We send the menu its button presses, so Bigscreen must not send them as well.
        setBigscreenSuppressed(true);
    }
    m_tick.start();
}

void Gamepad::giveBack()
{
    m_wanted = false;
    m_repeat.stop();
    m_since.start();
    if (!m_pads.empty()) {
        m_tick.start();
    }
}

// Take or give back each controller only once its buttons are up. Otherwise the game would miss a
// release and think a button is stuck down, or see the press that closed the menu.
void Gamepad::tick()
{
    const bool waitedEnough = m_since.elapsed() > 1500;
    if (m_wanted) {
        bool waiting = false;
        for (const auto &pad : m_pads) {
            if (pad->grabbed) {
                continue;
            }
            if (pad->mapper.isIdle() || waitedEnough) {
                pad->grabbed = ioctl(pad->fd, EVIOCGRAB, 1) == 0;
                if (!pad->grabbed && waitedEnough) {
                    qWarning() << "Another program has locked a controller";
                    continue;
                }
            }
            waiting |= !pad->grabbed;
        }
        if (!waiting) {
            m_tick.stop();
        }
        return;
    }
    const bool idle = std::all_of(m_pads.begin(), m_pads.end(), [](const auto &pad) {
        return pad->mapper.isIdle();
    });
    if (idle || waitedEnough) {
        release();
    }
}

void Gamepad::release()
{
    m_tick.stop();
    m_pads.clear();
    m_lastPad = nullptr;
    setBigscreenSuppressed(false);
    if (m_homeScreenShown) {
        m_homeScreenShown = false;
        setHomeScreenShown(true);
    }
}

void Gamepad::readPad(Pad *pad)
{
    input_event events[32];
    ssize_t size;
    while ((size = read(pad->fd, events, sizeof events)) > 0) {
        for (size_t i = 0; i < size / sizeof(input_event); ++i) {
            const auto action = pad->mapper.handle(events[i]);
            if (action && pad->grabbed && m_wanted) {
                report(pad, *action);
            }
        }
    }
    if (size == 0 || (size < 0 && errno != EAGAIN && errno != EINTR)) {
        // Unplugged. Drop it later, because its notifier is what called us.
        pad->notifier->setEnabled(false);
        QMetaObject::invokeMethod(this, [this, pad] {
            std::erase_if(m_pads, [pad](const auto &p) { return p.get() == pad; });
            if (m_pads.empty()) {
                release();
            }
        }, Qt::QueuedConnection);
    }
}

void Gamepad::report(Pad *pad, GamepadMapper::Action value)
{
    // Steam can mirror a controller as a second, virtual one. Count such a press once.
    const bool mirrored = m_lastPad && m_lastPad != pad && m_lastValue == value && m_lastAction.elapsed() < 60;
    m_lastPad = pad;
    m_lastValue = value;
    m_lastAction.start();
    if (mirrored) {
        return;
    }
    if (pad->mapper.heldDirection() == value) {
        m_repeat.start(400);
    }
    Q_EMIT action(value);
}

void Gamepad::setBigscreenSuppressed(bool suppressed)
{
    auto message = QDBusMessage::createMethodCall(s_service, s_path, u"org.freedesktop.DBus.Properties"_s, u"Set"_s);
    message << s_service << u"inputSuppressed"_s << QVariant::fromValue(QDBusVariant(suppressed));
    message.setAutoStartService(false);
    QDBusConnection::sessionBus().call(message, QDBus::NoBlock);
}

void Gamepad::setHomeScreenShown(bool shown)
{
    if (m_homeScreenShown == shown) {
        return;
    }
    m_homeScreenShown = shown;
    if (!m_pads.empty()) {
        return; // release() applies it
    }
    auto message = QDBusMessage::createMethodCall(s_service, s_path, s_service, shown ? u"beginIgnoreSuppression"_s : u"endIgnoreSuppression"_s);
    message.setAutoStartService(false);
    QDBusConnection::sessionBus().call(message, QDBus::NoBlock);
}
