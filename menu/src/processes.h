// SPDX-License-Identifier: GPL-2.0-or-later
// Works out which processes belong to an app, so closing one never stops another.
#pragma once

#include <QHash>
#include <QList>
#include <QSet>
#include <QString>

struct Process {
    int pid = 0;
    int parent = 0;
    QString command; // short name, e.g. "bwrap"
    QString commandLine;
    QString unit; // systemd unit, e.g. "app-org.kde.dolphin-123.scope"
};

class ProcessTable
{
public:
    static ProcessTable read(const QString &procRoot = QStringLiteral("/proc"), int userId = -1);

    void add(const Process &process);
    const Process *find(int pid) const;

    // "app-flatpak-com.example.App-123.scope" -> "com.example.App". Empty for system parts.
    static QString appIdOfUnit(const QString &unit);

    // Units started as apps, with their processes.
    QHash<QString, QSet<int>> appUnits() const;

    // Every process of the app that owns windowPid. otherWindows are windows of other apps, which
    // stay running. Returns nothing if the window belongs to the desktop itself.
    QSet<int> processesOf(int windowPid, const QString &appId, const QList<int> &otherWindows) const;

    // The processes to ask politely: the topmost ones that are not just sandbox wrappers.
    QSet<int> mainProcesses(const QSet<int> &processes) const;

    static bool sameApp(const QString &a, const QString &b);

private:
    QSet<int> tree(int root) const;
    int gameRoot(int pid) const;
    bool isProtected(int pid) const;

    QHash<int, Process> m_processes;
    QMultiHash<int, int> m_children;
};
