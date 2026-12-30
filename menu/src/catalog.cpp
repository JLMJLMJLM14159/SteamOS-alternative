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
    Q_EMIT pinnedChanged();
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
    m_shown.update(shown);
    Q_EMIT changed();
}

void Catalog::setTab(const QString &tab)
{
    if (m_tabs.contains(tab) && (tab != m_tab || !m_search.isEmpty())) {
        m_tab = tab;
        m_search.clear();
        refresh();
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
    }
}

void Catalog::reset()
{
    m_search.clear();
    m_tab = u"All"_s;
    refresh();
}

void Catalog::setPinnedKeys(const QStringList &keys)
{
    m_pinned = keys;
    m_pinned.removeDuplicates();
    Q_EMIT pinnedChanged();
}

QVariantList Catalog::pinned() const
{
    QVariantList result;
    for (const QString &key : m_pinned) {
        // One that was uninstalled is skipped, but remembered in case it comes back.
        const auto app = std::find_if(m_all.begin(), m_all.end(), [&](const CatalogApp &a) { return a.key == key; });
        if (app != m_all.end() && result.size() < MostPinned) {
            result << QVariantMap{{u"key"_s, app->key}, {u"name"_s, app->name}, {u"icon"_s, app->icon}};
        }
    }
    return result;
}

bool Catalog::togglePin(const QString &key)
{
    if (!m_pinned.removeOne(key)) {
        if (pinned().size() >= MostPinned) {
            return false;
        }
        m_pinned << key;
    }
    Q_EMIT pinnedChanged();
    Q_EMIT pinsEdited();
    return true;
}
