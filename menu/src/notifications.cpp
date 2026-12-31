// SPDX-License-Identifier: GPL-2.0-or-later
#include "notifications.h"

#include "apps.h"

#include <KConfigGroup>
#include <KSharedConfig>
#include <QDBusConnection>
#include <QDBusConnectionInterface>
#include <QDateTime>
#include <QJsonArray>
#include <QJsonDocument>
#include <QJsonObject>
#include <QRegularExpression>
#include <QTimer>

using namespace Qt::StringLiterals;

static constexpr int MaxCards = 3;
static constexpr int MaxRecent = 50;

static KConfigGroup config(const QString &name)
{
    return KSharedConfig::openConfig(u"console-sessionrc"_s)->group(name);
}

Notifications::Notifications(Apps *apps, QObject *parent)
    : QObject(parent)
    , m_apps(apps)
{
    // Looking at an app counts as having seen what it sent.
    connect(apps, &Apps::currentChanged, this, [this] {
        markSeen([key = m_apps->currentKey()](const QVariantMap &card) { return !key.isEmpty() && card.value(u"key"_s) == key; });
    });
}

template<typename Which>
void Notifications::markSeen(Which which)
{
    bool changed = false;
    for (QVariant &value : m_recent) {
        QVariantMap card = value.toMap();
        if (!card.value(u"seen"_s).toBool() && which(card)) {
            card.insert(u"seen"_s, true);
            value = card;
            changed = true;
        }
    }
    if (changed) {
        Q_EMIT missedChanged();
    }
}

QVariantList Notifications::missed() const
{
    QVariantList list;
    for (const QVariant &card : m_recent) {
        if (!card.toMap().value(u"seen"_s).toBool()) {
            list << card;
        }
    }
    return list;
}

bool Notifications::start()
{
    QDBusConnection bus = QDBusConnection::sessionBus();
    bus.registerObject(u"/org/freedesktop/Notifications"_s, this, QDBusConnection::ExportScriptableContents);
    // Leave it alone if something else, such as the normal desktop, already shows notifications.
    return bus.registerService(u"org.freedesktop.Notifications"_s);
}

QString Notifications::plainText(QString text)
{
    static const QRegularExpression lineBreak(u"<br\\s*/?>|\\s*\\n\\s*"_s, QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression tag(u"</?(b|i|u|a|img|p|html|span)\\b[^>]*>"_s, QRegularExpression::CaseInsensitiveOption);
    text.replace(lineBreak, u"\n"_s).remove(tag);
    return text.replace("&lt;"_L1, "<"_L1).replace("&gt;"_L1, ">"_L1).replace("&quot;"_L1, "\""_L1).replace("&#39;"_L1, "'"_L1)
        .replace("&apos;"_L1, "'"_L1).replace("&amp;"_L1, "&"_L1).trimmed();
}

bool Notifications::quiet() const
{
    return config(u"Notifications"_s).readEntry("DoNotDisturb", false);
}

void Notifications::setQuiet(bool quiet)
{
    KConfigGroup group = config(u"Notifications"_s);
    group.writeEntry("DoNotDisturb", quiet);
    group.sync();
    Q_EMIT quietChanged();
}

bool Notifications::popupAllowed(const QString &key) const
{
    if (quiet()) {
        return false;
    }
    const KConfigGroup general = config(u"Notifications"_s);
    const bool now = m_apps->currentIsGame() ? general.readEntry("PopupsInGames", true) : general.readEntry("PopupsOutsideGames", true);
    return now && (key.isEmpty() || config(u"Notification Apps"_s).readEntry(key, true));
}

uint Notifications::Notify(const QString &app_name, uint replaces_id, const QString &app_icon, const QString &summary,
                           const QString &body, const QStringList &actions, const QVariantMap &hints, int)
{
    const uint id = replaces_id ? replaces_id : ++m_lastId ? m_lastId : ++m_lastId;
    const int pid = calledFromDBus() ? int(connection().interface()->servicePid(message().service()).value()) : 0;
    const QString desktopEntry = hints.value(u"desktop-entry"_s).toString();
    const QString key = m_apps->keyFor(desktopEntry.isEmpty() ? app_name : desktopEntry, pid);
    const KService::Ptr app = Apps::service(key.isEmpty() ? desktopEntry : key);

    QVariantMap card{
        {u"id"_s, id},
        {u"key"_s, key.isEmpty() && app ? app->desktopEntryName() : key},
        {u"app"_s, app ? app->name() : app_name},
        {u"icon"_s, app && !app->icon().isEmpty() ? app->icon() : app_icon.isEmpty() ? u"preferences-desktop-notification"_s : app_icon},
        {u"title"_s, plainText(summary)},
        {u"text"_s, plainText(body)},
        {u"time"_s, QDateTime::currentDateTime().toString(Qt::ISODate)},
        {u"canOpen"_s, actions.contains("default"_L1)},
    };

    const auto isSame = [id](const QVariant &other) { return other.toMap().value(u"id"_s).toUInt() == id; };
    const bool seenNow = !key.isEmpty() && key == m_apps->currentKey();
    if (!hints.value(u"transient"_s).toBool()) {
        m_recent.removeIf(isSame);
        // Your own screenshots aren't something you missed.
        card.insert(u"seen"_s, seenNow || card.value(u"key"_s) == "org.consolesession.screenshot"_L1);
        m_recent.prepend(card);
        while (m_recent.size() > MaxRecent) {
            m_recent.removeLast();
        }
        m_apps->markAttention(key);
        Q_EMIT missedChanged();
    }
    m_cards.removeIf(isSame);
    if (!seenNow && popupAllowed(card.value(u"key"_s).toString())) {
        // Each update gets its own mark, so an old timer can't hide a newer card.
        static int serial = 0;
        const int mark = ++serial;
        card.insert(u"mark"_s, mark);
        m_cards.append(card);
        while (m_cards.size() > MaxCards) {
            m_cards.removeFirst();
        }
        const bool urgent = hints.value(u"urgency"_s).toInt() == 2;
        QTimer::singleShot(urgent ? 10000 : 5000, this, [this, id, mark] {
            for (const QVariant &other : std::as_const(m_cards)) {
                if (other.toMap().value(u"mark"_s).toInt() == mark) {
                    remove(id, 1);
                    return;
                }
            }
        });
    }
    Q_EMIT cardsChanged();
    return id;
}

void Notifications::remove(uint id, uint reason)
{
    if (m_cards.removeIf([id](const QVariant &card) { return card.toMap().value(u"id"_s).toUInt() == id; })) {
        Q_EMIT cardsChanged();
    }
    Q_EMIT NotificationClosed(id, reason);
}

void Notifications::openCard(uint id)
{
    for (const QVariant &value : std::as_const(m_cards)) {
        const QVariantMap card = value.toMap();
        if (card.value(u"id"_s).toUInt() == id) {
            open(card);
            break;
        }
    }
    remove(id, 2);
}

void Notifications::open(const QVariantMap &card)
{
    const uint id = card.value(u"id"_s).toUInt();
    if (card.value(u"canOpen"_s).toBool()) {
        Q_EMIT ActionInvoked(id, u"default"_s);
    }
    Q_EMIT opened();
    if (const QString key = card.value(u"key"_s).toString(); !key.isEmpty()) {
        m_apps->activate(key);
    }
    markSeen([id](const QVariantMap &other) { return other.value(u"id"_s).toUInt() == id; });
}

void Notifications::openMissed(uint id)
{
    const QVariantList cards = m_recent;
    for (const QVariant &value : cards) {
        if (value.toMap().value(u"id"_s).toUInt() == id) {
            open(value.toMap());
            return;
        }
    }
}

void Notifications::dismissMissed(uint id)
{
    markSeen([id](const QVariantMap &card) { return card.value(u"id"_s).toUInt() == id; });
}

void Notifications::dismissAll()
{
    markSeen([](const QVariantMap &) { return true; });
}

void Notifications::dismiss(uint id)
{
    remove(id, 2);
}

void Notifications::CloseNotification(uint id)
{
    remove(id, 3);
}

QStringList Notifications::GetCapabilities() const
{
    return {u"body"_s, u"body-markup"_s, u"actions"_s, u"persistence"_s};
}

QString Notifications::GetServerInformation(QString &vendor, QString &version, QString &spec_version) const
{
    vendor = u"console-session"_s;
    version = u"0.1"_s;
    spec_version = u"1.2"_s;
    return u"console-menu"_s;
}

QString Notifications::recentJson() const
{
    return QString::fromUtf8(QJsonDocument(QJsonArray::fromVariantList(m_recent)).toJson(QJsonDocument::Compact));
}

QString Notifications::settingsJson() const
{
    const KConfigGroup general = config(u"Notifications"_s);
    const KConfigGroup apps = config(u"Notification Apps"_s);
    QMap<QString, QString> names; // everything that has sent something, plus what is open or was switched off
    for (const QVariant &value : m_recent) {
        const QVariantMap card = value.toMap();
        names.insert(card.value(u"key"_s).toString(), card.value(u"app"_s).toString());
    }
    for (const AppEntry &entry : m_apps->open()->entries() + m_apps->background()->entries()) {
        names.insert(entry.key, entry.name);
    }
    const QStringList saved = apps.keyList();
    for (const QString &key : saved) {
        if (const KService::Ptr app = Apps::service(key)) {
            names.insert(key, app->name());
        }
    }
    names.remove(QString());
    QList<AppEntry> sorted;
    for (auto it = names.begin(); it != names.end(); ++it) {
        sorted << AppEntry{it.key(), it.value(), {}};
    }
    AppListModel::sort(sorted);
    QJsonArray list;
    for (const AppEntry &entry : std::as_const(sorted)) {
        list << QJsonObject{{u"key"_s, entry.key}, {u"name"_s, entry.name}, {u"on"_s, apps.readEntry(entry.key, true)}};
    }
    return QString::fromUtf8(QJsonDocument(QJsonObject{{u"quiet"_s, quiet()},
                                                       {u"inGames"_s, general.readEntry("PopupsInGames", true)},
                                                       {u"outsideGames"_s, general.readEntry("PopupsOutsideGames", true)},
                                                       {u"apps"_s, list}}).toJson(QJsonDocument::Compact));
}

bool Notifications::setSetting(const QString &name, bool on)
{
    KConfigGroup general = config(u"Notifications"_s);
    KConfigGroup apps = config(u"Notification Apps"_s);
    if (name == "quiet"_L1) {
        setQuiet(on);
        return true;
    }
    if (name == "inGames"_L1) {
        general.writeEntry("PopupsInGames", on);
    } else if (name == "outsideGames"_L1) {
        general.writeEntry("PopupsOutsideGames", on);
    } else if (name.startsWith("app:"_L1) && name.size() > 4) {
        apps.writeEntry(name.mid(4), on);
    } else {
        return false;
    }
    return general.sync();
}
