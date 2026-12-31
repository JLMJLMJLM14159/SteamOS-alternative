// SPDX-License-Identifier: GPL-2.0-or-later
// Receives the notifications apps send, shows them as cards and keeps the recent ones.
#pragma once

#include <QDBusContext>
#include <QObject>
#include <QVariantMap>

class Apps;

class Notifications : public QObject, protected QDBusContext
{
    Q_OBJECT
    Q_CLASSINFO("D-Bus Interface", "org.freedesktop.Notifications")
    Q_PROPERTY(bool quiet READ quiet WRITE setQuiet NOTIFY quietChanged)
    Q_PROPERTY(QVariantList cards READ cards NOTIFY cardsChanged)
    Q_PROPERTY(QVariantList missed READ missed NOTIFY missedChanged)
public:
    Notifications(Apps *apps, QObject *parent = nullptr);
    bool start();

    bool quiet() const; // do not disturb: no cards, but apps still turn red
    void setQuiet(bool quiet);
    QVariantList cards() const { return m_cards; }
    QVariantList missed() const; // newest first, until you open the app or dismiss them
    QString recentJson() const;
    QString settingsJson() const;
    bool setSetting(const QString &name, bool on);
    static QString plainText(QString text);

    Q_INVOKABLE void openCard(uint id);
    Q_INVOKABLE void dismiss(uint id);
    Q_INVOKABLE void openMissed(uint id);
    Q_INVOKABLE void dismissMissed(uint id);
    Q_INVOKABLE void dismissAll();

public Q_SLOTS:
    Q_SCRIPTABLE uint Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                             const QString &body, const QStringList &actions, const QVariantMap &hints, int expire_timeout);
    Q_SCRIPTABLE void CloseNotification(uint id);
    Q_SCRIPTABLE QStringList GetCapabilities() const;
    Q_SCRIPTABLE QString GetServerInformation(QString &vendor, QString &version, QString &spec_version) const;

Q_SIGNALS:
    Q_SCRIPTABLE void NotificationClosed(uint id, uint reason);
    Q_SCRIPTABLE void ActionInvoked(uint id, const QString &action_key);
    void quietChanged();
    void cardsChanged();
    void missedChanged();
    void opened();

private:
    void remove(uint id, uint reason);
    void open(const QVariantMap &card);
    template<typename Which>
    void markSeen(Which which);
    bool popupAllowed(const QString &key) const;

    Apps *m_apps;
    QVariantList m_cards;
    QVariantList m_recent;
    uint m_lastId = 0;
};
