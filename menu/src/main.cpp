// SPDX-License-Identifier: GPL-2.0-or-later
#include "apps.h"
#include "catalog.h"
#include "keyboards.h"
#include "menu.h"
#include "notifications.h"
#include "sound.h"
#include "system.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QCommandLineParser>
#include <QFile>
#include <QGuiApplication>
#include <QQmlApplicationEngine>
#include <QQmlContext>
#include <QQuickWindow>
#include <QSocketNotifier>

#include <csignal>
#include <fcntl.h>
#include <unistd.h>

using namespace Qt::StringLiterals;

static int s_stopPipe[2];

int main(int argc, char **argv)
{
    // Quit cleanly when the session stops us, so borrowed shortcuts go back. The signals aren't
    // blocked, because apps started from the menu would inherit that and couldn't be asked to quit.
    if (pipe2(s_stopPipe, O_CLOEXEC | O_NONBLOCK) != 0) {
        return 1;
    }
    struct sigaction stop = {};
    stop.sa_handler = [](int) {
        [[maybe_unused]] const ssize_t written = write(s_stopPipe[1], "x", 1);
    };
    sigaction(SIGTERM, &stop, nullptr);
    sigaction(SIGINT, &stop, nullptr);

    QGuiApplication app(argc, argv);
    app.setApplicationName(u"console-menu"_s);
    app.setDesktopFileName(u"org.consolesession.menu"_s);
    app.setQuitOnLastWindowClosed(false);
    // KDE's launch jobs hold a "quit lock". When one finishes while the menu is hidden, Qt would quit us.
    app.setQuitLockEnabled(false);

    QCommandLineParser parser;
    parser.addHelpOption();
    const QCommandLineOption restore(u"restore-shortcuts"_s, u"Give Alt+Tab and Print back to the desktop, then exit."_s);
    parser.addOption(restore);
    const QCommandLineOption check(u"check"_s, u"Load every screen without showing them, then exit. Used when building the system."_s);
    parser.addOption(check);
    const QCommandLineOption keyboard(u"keyboard"_s, u"Only stop the on-screen keyboard opening while there's a real one. Used on the login page."_s);
    parser.addOption(keyboard);
    parser.process(app);
    if (parser.isSet(restore)) {
        Menu::restoreShortcuts();
        return 0;
    }
    QSocketNotifier stopNotifier(s_stopPipe[0], QSocketNotifier::Read);
    QObject::connect(&stopNotifier, &QSocketNotifier::activated, &app, &QCoreApplication::quit);
    if (parser.isSet(keyboard)) {
        Keyboards keyboards;
        keyboards.start();
        return app.exec();
    }

    Apps apps;
    Notifications notifications(&apps);
    Sound sound(&apps);
    System system;
    Keyboards keyboards;
    Catalog catalog;
    const auto pins = [] { return KSharedConfig::openConfig(u"console-sessionrc"_s)->group(u"SideMenu"_s); };
    catalog.setFavouriteKeys(pins().readEntry("PinnedApps", QStringList()));
    QObject::connect(&catalog, &Catalog::favouritesEdited, &app, [&] {
        KConfigGroup group = pins();
        group.writeEntry("PinnedApps", catalog.favouriteKeys());
        group.sync();
    });
    Menu menu(&apps, &notifications, &sound, &system, &catalog, &keyboards);

    QQmlApplicationEngine engine;
    engine.rootContext()->setContextProperties({
        {u"menu"_s, QVariant::fromValue(&menu)},
        {u"apps"_s, QVariant::fromValue(&apps)},
        {u"notifications"_s, QVariant::fromValue(&notifications)},
        {u"sound"_s, QVariant::fromValue(&sound)},
        {u"system"_s, QVariant::fromValue(&system)},
        {u"catalog"_s, QVariant::fromValue(&catalog)},
    });
    engine.loadFromModule("org.consolesession.menu", "Main");
    if (engine.rootObjects().isEmpty()) {
        return 1;
    }
    if (parser.isSet(check)) {
        return 0;
    }
    menu.setWindow(engine.rootObjects().first()->findChild<QQuickWindow *>(u"menuWindow"_s));
    if (!menu.start()) {
        qWarning("The side menu is already running.");
        return 2;
    }
    keyboards.start();
    if (!notifications.start()) {
        qWarning("Another program already shows notifications, so the side menu won't.");
    }
    QFile failed(qEnvironmentVariable("XDG_RUNTIME_DIR") + u"/console-menu-failed"_s);
    if (failed.open(QIODevice::ReadOnly)) {
        const QString name = QString::fromUtf8(failed.readAll());
        failed.remove();
        notifications.Notify(u"Side menu"_s, 0, u"dialog-warning"_s, u"The menu crashed and restarted"_s,
                             u"Log saved: Side menu logs/"_s + name, {}, {{u"urgency"_s, 2}}, -1); // urgent ones stay up for longer
    }
    qInfo("Side menu started");
    return app.exec();
}
