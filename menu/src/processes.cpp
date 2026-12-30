// SPDX-License-Identifier: GPL-2.0-or-later
#include "processes.h"

#include <QCoreApplication>
#include <QDir>
#include <QFile>
#include <QFileInfo>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

static QByteArray readAll(const QString &path)
{
    QFile file(path);
    return file.open(QIODevice::ReadOnly) ? file.readAll() : QByteArray();
}

ProcessTable ProcessTable::read(const QString &procRoot, int userId)
{
    ProcessTable table;
    const QStringList entries = QDir(procRoot).entryList(QDir::Dirs | QDir::NoDotAndDotDot);
    for (const QString &entry : entries) {
        bool isNumber = false;
        const int pid = entry.toInt(&isNumber);
        const QString folder = procRoot + u'/' + entry + u'/';
        if (!isNumber || (userId >= 0 && QFileInfo(folder).ownerId() != uint(userId))) {
            continue;
        }
        // The name is in brackets and may itself contain brackets, so split at the last one.
        const QByteArray stat = readAll(folder + u"stat"_s);
        const qsizetype open = stat.indexOf('('), close = stat.lastIndexOf(')');
        const QList<QByteArray> rest = stat.mid(close + 2).split(' ');
        if (open < 0 || close < open || rest.size() < 2) {
            continue;
        }
        Process process;
        process.pid = pid;
        process.parent = rest[1].toInt();
        process.command = QString::fromUtf8(stat.mid(open + 1, close - open - 1));
        process.commandLine = QString::fromUtf8(readAll(folder + u"cmdline"_s).replace('\0', ' ')).trimmed();
        const QStringList cgroups = QString::fromUtf8(readAll(folder + u"cgroup"_s)).split(u'\n');
        for (const QString &line : cgroups) {
            if (!line.startsWith("0::"_L1)) {
                continue;
            }
            // Apps can make groups of their own inside their unit, so take the unit nearest the app slice.
            const QStringList parts = line.mid(3).split(u'/', Qt::SkipEmptyParts);
            for (const QString &part : parts) {
                if (part.endsWith(".scope"_L1) || (part.endsWith(".service"_L1) && !part.startsWith("user@"_L1))) {
                    process.unit = part;
                    break;
                }
            }
        }
        table.add(process);
    }
    return table;
}

void ProcessTable::add(const Process &process)
{
    m_processes.insert(process.pid, process);
    m_children.insert(process.parent, process.pid);
}

const Process *ProcessTable::find(int pid) const
{
    const auto it = m_processes.constFind(pid);
    return it == m_processes.constEnd() ? nullptr : &*it;
}

QString ProcessTable::appIdOfUnit(const QString &unit)
{
    if (!unit.startsWith("app-"_L1)) {
        return {};
    }
    QString name = unit.mid(4);
    name.chop(name.endsWith(".scope"_L1) ? 6 : name.endsWith(".service"_L1) ? 8 : 0);
    if (const qsizetype at = name.indexOf(u'@'); at >= 0) {
        name.truncate(at); // app-NAME@random.service
    } else {
        static const QRegularExpression number(u"-[0-9a-fA-F]+$"_s); // app-NAME-123.scope
        name.remove(number);
    }
    // systemd writes "-" inside names as "\x2d"
    static const QRegularExpression escaped(uR"(\\x([0-9a-fA-F]{2}))"_s);
    QByteArray plain = name.toUtf8();
    for (auto match = escaped.match(QString::fromUtf8(plain)); match.hasMatch(); match = escaped.match(QString::fromUtf8(plain))) {
        plain.replace(match.captured(0).toUtf8(), QByteArray(1, char(match.captured(1).toInt(nullptr, 16))));
    }
    name = QString::fromUtf8(plain);
    // Some launchers put their own name in front.
    static const QRegularExpression launcher(u"^(flatpak|gnome|KDE|dbus-:[0-9.]+)-"_s);
    return name.remove(launcher);
}

bool ProcessTable::sameApp(const QString &a, const QString &b)
{
    const auto plain = [](QString id) {
        if (id.endsWith(".desktop"_L1)) {
            id.chop(8);
        }
        return id.toLower();
    };
    return !a.isEmpty() && plain(a) == plain(b);
}

bool ProcessTable::isProtected(int pid) const
{
    static const QSet<QString> desktop{u"kwin_wayland"_s, u"kwin_wayland_wr"_s, u"plasmashell"_s, u"Xwayland"_s, u"systemd"_s,
                                       u"dbus-daemon"_s, u"dbus-broker"_s, u"dbus-broker-lau"_s, u"kded6"_s, u"ksmserver"_s,
                                       u"startplasma-way"_s, u"plasma_session"_s, u"plasma-bigscree"_s, u"console-menu"_s};
    const Process *process = find(pid);
    return pid <= 1 || !process || pid == QCoreApplication::applicationPid() || desktop.contains(process->command);
}

QHash<QString, QSet<int>> ProcessTable::appUnits() const
{
    QHash<QString, QSet<int>> units;
    for (const Process &process : m_processes) {
        if (!appIdOfUnit(process.unit).isEmpty()) {
            units[process.unit].insert(process.pid);
        }
    }
    return units;
}

QSet<int> ProcessTable::tree(int root) const
{
    QSet<int> found;
    QList<int> queue{root};
    while (!queue.isEmpty()) {
        const int pid = queue.takeLast();
        if (!found.contains(pid) && m_processes.contains(pid)) {
            found.insert(pid);
            queue += m_children.values(pid);
        }
    }
    return found;
}

// Steam runs each game under a small "reaper" process. Starting from it catches launchers, Proton and
// anti-cheat helpers that sit beside the game's own window.
int ProcessTable::gameRoot(int pid) const
{
    QSet<int> seen;
    for (int current = pid; const Process *process = find(current); current = process->parent) {
        if (seen.contains(current)) {
            break;
        }
        seen.insert(current);
        if (process->commandLine.contains("SteamLaunch AppId="_L1)) {
            return current;
        }
    }
    return pid;
}

QSet<int> ProcessTable::processesOf(int windowPid, const QString &appId, const QList<int> &otherWindows) const
{
    if (isProtected(windowPid)) {
        return {};
    }
    const QString unit = find(windowPid)->unit;
    const int root = gameRoot(windowPid);
    QSet<int> result;
    if (root == windowPid && sameApp(appIdOfUnit(unit), appId)) {
        result = appUnits().value(unit);
    } else {
        result = tree(root);
    }
    // Keep other apps that this one started, such as a game started by its launcher.
    for (const int other : otherWindows) {
        const int otherRoot = gameRoot(other);
        if (other != windowPid && otherRoot != root && !tree(otherRoot).contains(windowPid)) {
            result -= tree(otherRoot);
        }
    }
    result.removeIf([this](int pid) {
        return isProtected(pid);
    });
    return result;
}

QSet<int> ProcessTable::mainProcesses(const QSet<int> &processes) const
{
    static const QSet<QString> wrappers{u"bwrap"_s, u"flatpak"_s, u"xdg-dbus-proxy"_s, u"sh"_s, u"bash"_s, u"zypak-helper"_s, u"zypak-sandbox"_s};
    QSet<int> result;
    QList<int> queue;
    for (const int pid : processes) {
        if (const Process *process = find(pid); process && !processes.contains(process->parent)) {
            queue << pid;
        }
    }
    while (!queue.isEmpty()) {
        const int pid = queue.takeLast();
        if (!wrappers.contains(find(pid)->command)) {
            result.insert(pid);
            continue;
        }
        const QList<int> children = m_children.values(pid);
        for (const int child : children) {
            if (processes.contains(child)) {
                queue << child;
            }
        }
    }
    return result;
}
