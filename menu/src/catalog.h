// SPDX-License-Identifier: GPL-2.0-or-later
// Every installed app for the Apps page: tabs, search and favourites.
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
    Q_PROPERTY(QVariantList favourites READ favourites NOTIFY favouritesChanged)
public:
    using QObject::QObject;

    static QStringList tabsOf(const QStringList &categories);
    static bool matches(const CatalogApp &app, const QString &search);

    void setApps(const QList<CatalogApp> &apps);
    void setFavouriteKeys(const QStringList &keys);
    QStringList favouriteKeys() const { return m_favourites; }

    AppListModel *apps() { return &m_shown; }
    QStringList tabs() const { return m_tabs; } // only the ones with something in them
    QString tab() const { return m_tab; }
    void setTab(const QString &tab);
    QString search() const { return m_search; }
    void setSearch(const QString &search);
    void setExtras(const QList<AppEntry> &extras); // results that aren't apps
    QVariantList favourites() const; // in the order they were added

    Q_INVOKABLE bool isFavourite(const QString &key) const { return m_favourites.contains(key); }
    Q_INVOKABLE void toggleFavourite(const QString &key);
    void moveFavourite(const QString &key, int step);
    Q_INVOKABLE void stepTab(int step);
    Q_INVOKABLE void reset(); // back to All with no search

Q_SIGNALS:
    void changed();
    void searchChanged();
    void favouritesChanged();
    void favouritesEdited(); // the user changed them, so save

private:
    void refresh();

    QList<CatalogApp> m_all;
    QStringList m_tabs{QStringLiteral("All")};
    QString m_tab = QStringLiteral("All");
    QString m_search;
    QList<AppEntry> m_extras;
    QStringList m_favourites;
    AppListModel m_shown;
};
