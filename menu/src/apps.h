// SPDX-License-Identifier: GPL-2.0-or-later
// Keeps track of open and background apps, and switches between, closes and stops them.
#pragma once

#include "applistmodel.h"
#include "processes.h"

#include <KService>
#include <QDateTime>
#include <QPersistentModelIndex>
#include <QSet>
#include <QTimer>

namespace TaskManager
{
class TasksModel;
}

struct TrayItem {
    QString service;
    QString path;
    QString id;
    QString title;
    int pid = 0;
};

class Apps : public QObject
{
    Q_OBJECT
    Q_PROPERTY(AppListModel *open READ open CONSTANT)
    Q_PROPERTY(AppListModel *background READ background CONSTANT)
    Q_PROPERTY(QVariantMap current READ current NOTIFY currentChanged)
public:
    explicit Apps(QObject *parent = nullptr);

    AppListModel *open() { return &m_open; }
    AppListModel *background() { return &m_background; }
    QVariantMap current() const;
    QString currentKey() const { return m_current; }
    bool currentIsGame() const;

    // While held, the current app stays the one you were using, even though the menu has the focus.
    void holdCurrent(bool hold);
    void refreshBackground();
    void switchBy(int step);
    void markAttention(const QString &key);
    // Finds the listed app for a notification or sound, by app name or process.
    QString keyFor(const QString &appId, int pid) const;
    static KService::Ptr service(const QString &key);
    static void launch(const KService::Ptr &service);

    Q_INVOKABLE void activate(const QString &key);
    Q_INVOKABLE void close(const QString &key);
    void activateOrLaunch(const KService::Ptr &service);
    Q_INVOKABLE bool forceQuit(const QString &key);
    Q_INVOKABLE void showHome();

Q_SIGNALS:
    void currentChanged();
    void homeScreenShownChanged(bool shown);

private:
    struct Window {
        QPersistentModelIndex index;
        QString key;
        int pid = 0;
        bool active = false;
        bool fullScreen = false;
        QDateTime lastUsed;
    };
    struct Background {
        QSet<int> processes;
        TrayItem tray;
    };
    void rebuild();
    void applyBackground(const ProcessTable &table, const QList<TrayItem> &tray);
    QList<int> windowPids(const QString &exceptKey = {}) const;
    QSet<int> processesOf(const ProcessTable &table, const QString &key) const;

    TaskManager::TasksModel *m_tasks;
    AppListModel m_open;
    AppListModel m_background;
    QList<Window> m_windows;
    QHash<QString, Background> m_backgroundApps;
    QHash<QString, QDateTime> m_openedAt;
    QHash<QString, QVariant> m_icons;
    QSet<QString> m_attention;
    QString m_current;
    QTimer m_rebuild;
    bool m_held = false;
    bool m_scanning = false;
    bool m_homeShown = false;
};
