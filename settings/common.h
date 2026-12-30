// SPDX-License-Identifier: GPL-2.0-or-later
// Small helpers our Settings pages share.
#pragma once

#include <KConfigGroup>
#include <KPluginFactory>
#include <KQuickConfigModule>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusMessage>
#include <QDBusPendingCallWatcher>
#include <QDBusPendingReply>

using namespace Qt::StringLiterals;

class Page : public KQuickConfigModule
{
public:
    Page(QObject *parent, const KPluginMetaData &data)
        : KQuickConfigModule(parent, data)
    {
        setButtons({}); // changes apply straight away
    }

protected:
    // groups is one group, or a group inside another.
    static KConfigGroup config(const QString &file, const QStringList &groups)
    {
        const auto shared = KSharedConfig::openConfig(file);
        KConfigGroup group = shared->group(groups.first());
        return groups.size() > 1 ? group.group(groups.at(1)) : group;
    }
    template<typename T>
    static void save(const QString &file, const QStringList &groups, const char *key, const T &value)
    {
        KConfigGroup group = config(file, groups);
        group.writeEntry(key, value, KConfigGroup::Notify);
        group.sync();
    }
    // Asks another program to do something, without waiting. done gets an error message, or nothing if it worked.
    template<typename Done>
    void ask(const QString &service, const QString &path, const QString &interface, const QString &method, const QVariantList &arguments, Done done)
    {
        auto message = QDBusMessage::createMethodCall(service, path, interface, method);
        message.setArguments(arguments);
        auto *watcher = new QDBusPendingCallWatcher(QDBusConnection::sessionBus().asyncCall(message), this);
        connect(watcher, &QDBusPendingCallWatcher::finished, this, [watcher, done] {
            watcher->deleteLater();
            done(watcher->isError() ? watcher->error().message() : QString());
        });
    }
    void tell(const QString &service, const QString &path, const QString &interface, const QString &method, const QVariantList &arguments = {})
    {
        ask(service, path, interface, method, arguments, [](const QString &) { });
    }
};
