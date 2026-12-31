// SPDX-License-Identifier: GPL-2.0-or-later
#include "catalog.h"

#include <algorithm>

using namespace Qt::StringLiterals;

static const QList<std::pair<QString, QStringList>> s_tabs{
    {u"Games"_s, {u"Game"_s}},
    {u"Internet"_s, {u"Network"_s}},
    {u"Sound & Video"_s, {u"AudioVideo"_s, u"Audio"_s, u"Video"_s}},
    {u"Graphics"_s, {u"Graphics"_s}},
    {u"Office"_s, {u"Office"_s}},
    {u"Learning"_s, {u"Education"_s, u"Science"_s}},
    {u"Development"_s, {u"Development"_s}},
    {u"Tools"_s, {u"Utility"_s}},
    {u"System"_s, {u"System"_s, u"Settings"_s}},
};

QStringList Catalog::tabsOf(const QStringList &categories)
{
    QStringList result;
    for (const auto &[tab, names] : s_tabs) {
        if (std::any_of(names.begin(), names.end(), [&](const QString &name) { return categories.contains(name); })) {
            result << tab;
        }
    }
    return result.isEmpty() ? QStringList{u"Other"_s} : result;
}

bool Catalog::matches(const CatalogApp &app, const QString &search)
{
    // Every word has to appear somewhere, in any order.
    const QStringList wanted = search.split(u' ', Qt::SkipEmptyParts);
    return std::all_of(wanted.begin(), wanted.end(), [&](const QString &word) {
        return app.name.contains(word, Qt::CaseInsensitive)
            || std::any_of(app.words.begin(), app.words.end(), [&](const QString &other) { return other.startsWith(word, Qt::CaseInsensitive); });
    });
}

void Catalog::setApps(const QList<CatalogApp> &apps)
{
    m_all = apps;
    QStringList used;
    for (const CatalogApp &app : apps) {
        used += tabsOf(app.categories);
    }
    m_tabs = {u"All"_s};
    for (const auto &tab : s_tabs) {
        if (used.contains(tab.first)) {
            m_tabs << tab.first;
        }
    }
    if (used.contains(u"Other"_s)) {
        m_tabs << u"Other"_s;
    }
    if (!m_tabs.contains(m_tab)) {
        m_tab = u"All"_s;
    }
    refresh();
    Q_EMIT favouritesChanged();
}

void Catalog::refresh()
{
    QList<AppEntry> shown;
    const bool searching = !m_search.trimmed().isEmpty();
    for (const CatalogApp &app : std::as_const(m_all)) {
        if (searching ? matches(app, m_search) : m_tab == "All"_L1 || tabsOf(app.categories).contains(m_tab)) {
            shown << AppEntry{app.key, app.name, app.icon};
        }
    }
    if (searching) {
        shown += m_extras;
    }
    m_shown.update(shown);
    Q_EMIT changed();
}

void Catalog::setTab(const QString &tab)
{
    if (m_tabs.contains(tab) && (tab != m_tab || !m_search.isEmpty())) {
        m_tab = tab;
        m_search.clear();
        refresh();
        Q_EMIT searchChanged();
    }
}

void Catalog::stepTab(int step)
{
    const int last = int(m_tabs.size()) - 1;
    setTab(m_tabs[std::clamp(int(m_tabs.indexOf(m_tab)) + step, 0, last)]);
}

void Catalog::setSearch(const QString &search)
{
    if (search != m_search) {
        m_search = search;
        refresh();
        Q_EMIT searchChanged();
    }
}

void Catalog::setExtras(const QList<AppEntry> &extras)
{
    if (extras != m_extras) {
        m_extras = extras;
        refresh();
    }
}

void Catalog::moveFavourite(const QString &key, int step)
{
    // Past ones that are uninstalled, because those aren't shown.
    const auto installed = [this](const QString &other) {
        return std::any_of(m_all.begin(), m_all.end(), [&](const CatalogApp &app) { return app.key == other; });
    };
    const qsizetype from = m_favourites.indexOf(key);
    qsizetype to = from + step;
    while (to >= 0 && to < m_favourites.size() && !installed(m_favourites[to])) {
        to += step;
    }
    if (from >= 0 && to >= 0 && to < m_favourites.size()) {
        m_favourites.move(from, to);
        Q_EMIT favouritesChanged();
        Q_EMIT favouritesEdited();
    }
}

void Catalog::reset()
{
    m_search.clear();
    m_tab = u"All"_s;
    refresh();
    Q_EMIT searchChanged();
}

void Catalog::setFavouriteKeys(const QStringList &keys)
{
    m_favourites = keys;
    m_favourites.removeDuplicates();
    Q_EMIT favouritesChanged();
}

QVariantList Catalog::favourites() const
{
    QVariantList result;
    for (const QString &key : m_favourites) {
        // One that was uninstalled is skipped, but remembered in case it comes back.
        const auto app = std::find_if(m_all.begin(), m_all.end(), [&](const CatalogApp &a) { return a.key == key; });
        if (app != m_all.end()) {
            result << QVariantMap{{u"key"_s, app->key}, {u"name"_s, app->name}, {u"icon"_s, app->icon}};
        }
    }
    return result;
}

void Catalog::toggleFavourite(const QString &key)
{
    if (!m_favourites.removeOne(key)) {
        m_favourites << key;
    }
    Q_EMIT favouritesChanged();
    Q_EMIT favouritesEdited();
}
