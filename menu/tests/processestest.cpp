// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/processes.h"

#include <QDir>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class ProcessesTest : public QObject
{
    Q_OBJECT
    ProcessTable m_table;
    static constexpr auto SteamUnit = "app-steam-100.scope";
    static constexpr auto ModrinthUnit = "app-flatpak-com.modrinth.ModrinthApp-300.scope";

    void add(int pid, int parent, const char *command, const char *unit, const char *line = "")
    {
        m_table.add({pid, parent, QString::fromLatin1(command), QString::fromLatin1(line), QString::fromLatin1(unit)});
    }

private Q_SLOTS:
    void init()
    {
        m_table = {};
        add(1, 0, "systemd", "init.scope");
        add(10, 1, "kwin_wayland", "plasma-kwin_wayland.service");
        add(11, 1, "plasmashell", "plasma-plasmashell.service");
        // Steam with one game, started through Proton
        add(100, 1, "steam", SteamUnit, "steam");
        add(101, 100, "steamwebhelper", SteamUnit);
        add(110, 100, "reaper", SteamUnit, "/x/reaper SteamLaunch AppId=42 -- proton waitforexitandrun game.exe");
        add(111, 110, "python3", SteamUnit);
        add(112, 111, "wineserver", SteamUnit);
        add(113, 111, "game.exe", SteamUnit);
        // Modrinth in Flatpak, with Minecraft running inside it
        add(300, 1, "bwrap", ModrinthUnit);
        add(301, 300, "bwrap", ModrinthUnit);
        add(302, 301, "modrinth-app", ModrinthUnit);
        add(303, 302, "java", ModrinthUnit);
        // Chrome, with a helper that left the family tree
        add(400, 1, "chrome", "app-google\\x2dchrome-400.scope");
        add(401, 400, "chrome", "app-google\\x2dchrome-400.scope");
        add(402, 1, "chrome_crashpad", "app-google\\x2dchrome-400.scope");
    }

    void unitNames_data()
    {
        QTest::addColumn<QString>("unit");
        QTest::addColumn<QString>("id");
        QTest::newRow("scope") << u"app-org.kde.dolphin-1234.scope"_s << u"org.kde.dolphin"_s;
        QTest::newRow("service") << u"app-org.kde.dolphin@0a1b2c.service"_s << u"org.kde.dolphin"_s;
        QTest::newRow("flatpak") << u"app-flatpak-com.discordapp.Discord-99.scope"_s << u"com.discordapp.Discord"_s;
        QTest::newRow("escaped") << uR"(app-google\x2dchrome-400.scope)"_s << u"google-chrome"_s;
        QTest::newRow("system part") << u"plasma-kwin_wayland.service"_s << QString();
    }
    void unitNames()
    {
        QFETCH(QString, unit);
        QTEST(ProcessTable::appIdOfUnit(unit), "id");
    }

    void steamGameLeavesSteamRunning()
    {
        QCOMPARE(m_table.processesOf(113, u"steam_app_42"_s, {100}), (QSet<int>{110, 111, 112, 113}));
    }
    void steamLeavesGameRunning()
    {
        QCOMPARE(m_table.processesOf(100, u"steam"_s, {113}), (QSet<int>{100, 101}));
    }
    void minecraftLeavesLauncherRunning()
    {
        QCOMPARE(m_table.processesOf(303, u"Minecraft 1.21"_s, {302}), QSet<int>{303});
    }
    void launcherLeavesMinecraftRunning()
    {
        QCOMPARE(m_table.processesOf(302, u"com.modrinth.ModrinthApp"_s, {303}), (QSet<int>{300, 301, 302}));
    }
    void wholeAppIncludesStrayHelpers()
    {
        QCOMPARE(m_table.processesOf(400, u"google-chrome.desktop"_s, {113, 303}), (QSet<int>{400, 401, 402}));
    }
    void desktopIsNeverStopped()
    {
        QVERIFY(m_table.processesOf(10, u"anything"_s, {}).isEmpty());
        QVERIFY(m_table.processesOf(11, u"anything"_s, {}).isEmpty());
        QVERIFY(m_table.processesOf(1, u"anything"_s, {}).isEmpty());
        QVERIFY(m_table.processesOf(0, u"anything"_s, {}).isEmpty());
        QVERIFY(m_table.processesOf(9999, u"anything"_s, {}).isEmpty());
    }
    void politeQuitSkipsSandboxWrappers()
    {
        QCOMPARE(m_table.mainProcesses({300, 301, 302}), QSet<int>{302});
        QCOMPARE(m_table.mainProcesses({400, 401}), QSet<int>{400});
    }
    void readsProc()
    {
        QTemporaryDir root;
        const auto write = [&](const QString &name, const QByteArray &data) {
            QFile file(root.filePath(u"77/"_s + name));
            QVERIFY(file.open(QIODevice::WriteOnly));
            file.write(data);
        };
        QVERIFY(QDir(root.path()).mkpath(u"77"_s));
        QVERIFY(QDir(root.path()).mkpath(u"self"_s));
        write(u"stat"_s, "77 (odd) name (x) S 5 77 77 0");
        write(u"cmdline"_s, QByteArray("odd\0--flag\0", 11));
        write(u"cgroup"_s, "0::/user.slice/user-1000.slice/user@1000.service/app.slice/app-org.test.App-77.scope/inner.scope\n");
        const ProcessTable table = ProcessTable::read(root.path());
        const Process *process = table.find(77);
        QVERIFY(process);
        QCOMPARE(process->parent, 5);
        QCOMPARE(process->command, u"odd) name (x"_s);
        QCOMPARE(process->commandLine, u"odd --flag"_s);
        QCOMPARE(process->unit, u"app-org.test.App-77.scope"_s);
    }
};

QTEST_GUILESS_MAIN(ProcessesTest)
#include "processestest.moc"
