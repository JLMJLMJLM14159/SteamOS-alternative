// SPDX-License-Identifier: GPL-2.0-or-later
#include "applistmodel.h"

#include <QCollator>

#include <algorithm>

void AppListModel::sort(QList<AppEntry> &entries)
{
    QCollator collator;
    collator.setCaseSensitivity(Qt::CaseInsensitive);
    collator.setNumericMode(true);
    std::sort(entries.begin(), entries.end(), [&](const AppEntry &a, const AppEntry &b) {
        if (a.rank != b.rank) {
            return a.rank < b.rank;
        }
        const int order = collator.compare(a.name, b.name);
        return order ? order < 0 : a.key < b.key;
    });
}

void AppListModel::update(QList<AppEntry> entries)
{
    sort(entries);
    const qsizetype before = m_entries.size();
    const auto place = [](const QList<AppEntry> &list, const AppEntry &entry) {
        return std::find_if(list.begin(), list.end(), [&](const AppEntry &e) {
            return e.key == entry.key && e.name == entry.name && e.rank == entry.rank;
        });
    };
    for (int row = int(m_entries.size()) - 1; row >= 0; --row) {
        if (place(entries, m_entries[row]) == entries.end()) {
            beginRemoveRows({}, row, row);
            m_entries.removeAt(row);
            endRemoveRows();
        }
    }
    // Both lists now share one order, so anything out of step is new.
    for (int row = 0; row < entries.size(); ++row) {
        if (row >= m_entries.size() || m_entries[row].key != entries[row].key) {
            beginInsertRows({}, row, row);
            m_entries.insert(row, entries[row]);
            endInsertRows();
        } else if (!(m_entries[row] == entries[row])) {
            m_entries[row] = entries[row];
            Q_EMIT dataChanged(index(row), index(row));
        }
    }
    if (before != m_entries.size()) {
        Q_EMIT countChanged();
    }
}

QString AppListModel::neighbour(const QString &key, int step) const
{
    if (m_entries.isEmpty()) {
        return {};
    }
    const int size = int(m_entries.size());
    for (int row = 0; row < size; ++row) {
        if (m_entries[row].key == key) {
            return m_entries[((row + step) % size + size) % size].key;
        }
    }
    return step > 0 ? m_entries.first().key : m_entries.last().key;
}

int AppListModel::rowCount(const QModelIndex &parent) const
{
    return parent.isValid() ? 0 : count();
}

QVariant AppListModel::data(const QModelIndex &index, int role) const
{
    if (!checkIndex(index, CheckIndexOption::IndexIsValid)) {
        return {};
    }
    const AppEntry &entry = m_entries[index.row()];
    switch (role) {
    case KeyRole:
        return entry.key;
    case NameRole:
        return entry.name;
    case IconRole:
        return entry.icon;
    case AttentionRole:
        return entry.attention;
    case CurrentRole:
        return entry.current;
    case NoteRole:
        return entry.note;
    }
    return {};
}

QHash<int, QByteArray> AppListModel::roleNames() const
{
    return {{KeyRole, "key"}, {NameRole, "name"}, {IconRole, "appIcon"}, {AttentionRole, "attention"}, {CurrentRole, "current"}, {NoteRole, "note"}};
}
