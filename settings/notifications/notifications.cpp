// SPDX-License-Identifier: GPL-2.0-or-later
// The Notifications page in Bigscreen's Settings. The side menu does the work; this asks it over D-Bus.
#include <KPluginFactory>
#include <KQuickConfigModule>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusReply>
#include <QJsonDocument>

using namespace Qt::StringLiterals;

class ConsoleNotifications : public KQuickConfigModule
{
    Q_OBJECT
    Q_PROPERTY(QVariantMap settings READ settings NOTIFY changed)
    Q_PROPERTY(QVariantList recent READ recent NOTIFY changed)
public:
    ConsoleNotifications(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
    {
        setButtons({});
        refresh();
    }
    QVariantMap settings() const { return m_settings; }
    QVariantList recent() const { return m_recent; }

    Q_INVOKABLE void refresh()
    {
        m_settings = ask(u"NotificationSettings"_s).toVariant().toMap();
        m_recent = ask(u"RecentNotifications"_s).toVariant().toList();
        Q_EMIT changed();
    }
    Q_INVOKABLE void set(const QString &name, bool on)
    {
        auto message = call(u"SetNotificationSetting"_s);
        message << name << on;
        QDBusConnection::sessionBus().call(message, QDBus::Block, 1000);
    }

Q_SIGNALS:
    void changed();

private:
    static QDBusMessage call(const QString &method)
    {
        return QDBusMessage::createMethodCall(u"org.consolesession.Menu"_s, u"/Menu"_s, u"org.consolesession.Menu"_s, method);
    }
    static QJsonDocument ask(const QString &method)
    {
        const QDBusReply<QString> reply = QDBusConnection::sessionBus().call(call(method), QDBus::Block, 1000);
        return QJsonDocument::fromJson(reply.value().toUtf8());
    }
    QVariantMap m_settings;
    QVariantList m_recent;
};

K_PLUGIN_CLASS_WITH_JSON(ConsoleNotifications, "kcm_console_notifications.json")

#include "notifications.moc"
