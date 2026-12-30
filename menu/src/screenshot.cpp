// SPDX-License-Identifier: GPL-2.0-or-later
#include "screenshot.h"

#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>
#include <QDBusUnixFileDescriptor>
#include <QDebug>
#include <QtConcurrentRun>

#include <fcntl.h>
#include <poll.h>
#include <sys/mman.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

// Copies the picture into a memory-only file. Returns its descriptor, or -1.
static int receive(int pipe)
{
    const int memory = memfd_create("screenshot", MFD_CLOEXEC);
    char buffer[65536];
    bool good = memory >= 0;
    while (good) {
        pollfd waiting{pipe, POLLIN, 0};
        if (poll(&waiting, 1, 5000) <= 0) {
            good = false;
            break;
        }
        const ssize_t size = read(pipe, buffer, sizeof buffer);
        if (size == 0) {
            break;
        }
        good = size > 0 && write(memory, buffer, size) == size;
    }
    close(pipe);
    if (!good && memory >= 0) {
        close(memory);
    }
    return good ? memory : -1;
}

void takeScreenshot(QObject *owner, std::function<void()> handedOver)
{
    int ends[2];
    if (pipe2(ends, O_CLOEXEC) != 0) {
        return;
    }
    auto message = QDBusMessage::createMethodCall(u"org.kde.KWin"_s, u"/org/kde/KWin/ScreenShot2"_s, u"org.kde.KWin.ScreenShot2"_s, u"CaptureActiveScreen"_s);
    message << QVariantMap{{u"native-resolution"_s, true}} << QVariant::fromValue(QDBusUnixFileDescriptor(ends[1]));
    const auto call = QDBusConnection::sessionBus().asyncCall(message);
    close(ends[1]);
    const QFuture<int> picture = QtConcurrent::run(receive, ends[0]);
    auto *watcher = new QDBusPendingCallWatcher(call, owner);
    QObject::connect(watcher, &QDBusPendingCallWatcher::finished, owner, [watcher, picture, owner, handedOver] {
        watcher->deleteLater();
        const QDBusPendingReply<QVariantMap> reply = *watcher;
        const QVariantMap info = reply.isError() ? QVariantMap() : reply.value();
        if (reply.isError()) {
            qWarning() << "Screenshot failed:" << reply.error().message();
        }
        QFuture<int>(picture).then(owner, [info, handedOver](int memory) {
            if (memory < 0) {
                return;
            }
            if (!info.isEmpty()) {
                auto add = QDBusMessage::createMethodCall(u"org.consolesession.Screenshot"_s, u"/Screenshot"_s, u"org.consolesession.Screenshot"_s, u"Add"_s);
                add << QVariant::fromValue(QDBusUnixFileDescriptor(memory)) << info.value(u"width"_s).toInt() << info.value(u"height"_s).toInt()
                    << info.value(u"stride"_s).toInt() << info.value(u"format"_s).toInt();
                QDBusConnection::sessionBus().call(add, QDBus::NoBlock);
                handedOver();
            }
            close(memory);
        });
    });
}
