// SPDX-License-Identifier: GPL-2.0-or-later
// Every installed app for the Apps page: tabs, search and pinned apps.
#pragma once

#include "applistmodel.h"

#include <QObject>
#include <QStringList>
#include <QVariantList>

struct CatalogApp {
    QString key; // the name of its shortcut file
    QString name;
    QVariant icon;
    QStringList categories; // as the app wrote them
    QStringList words; // other things people may search for
};

class Catalog : public QObject
{
    Q_OBJECT
    Q_PROPERTY(AppListModel *apps READ apps CONSTANT)
    Q_PROPERTY(QStringList tabs READ tabs NOTIFY changed)
    Q_PROPERTY(QString tab READ tab WRITE setTab NOTIFY changed)
    Q_PROPERTY(QString search READ search WRITE setSearch NOTIFY changed)
    Q_PROPERTY(QVariantList pinned READ pinned NOTIFY pinnedChanged)
public:
    static constexpr int MostPinned = 7; // what fits in one row

    using QObject::QObject;

    static QStringList tabsOf(const QStringList &categories);
    static bool matches(const CatalogApp &app, const QString &search);

    void setApps(const QList<CatalogApp> &apps);
    void setPinnedKeys(const QStringList &keys);
    QStringList pinnedKeys() const { return m_pinned; }

    AppListModel *apps() { return &m_shown; }
    QStringList tabs() const { return m_tabs; } // only the ones with something in them
    QString tab() const { return m_tab; }
    void setTab(const QString &tab);
    QString search() const { return m_search; }
    void setSearch(const QString &search);
    QVariantList pinned() const; // in the order they were pinned

    Q_INVOKABLE bool isPinned(const QString &key) const { return m_pinned.contains(key); }
    Q_INVOKABLE bool togglePin(const QString &key); // false when the row is full
    Q_INVOKABLE void stepTab(int step);
    Q_INVOKABLE void reset(); // back to All with no search

Q_SIGNALS:
    void changed();
    void pinnedChanged();
    void pinsEdited(); // the user changed them, so save

private:
    void refresh();

    QList<CatalogApp> m_all;
    QStringList m_tabs{QStringLiteral("All")};
    QString m_tab = QStringLiteral("All");
    QString m_search;
    QStringList m_pinned;
    AppListModel m_shown;
};
