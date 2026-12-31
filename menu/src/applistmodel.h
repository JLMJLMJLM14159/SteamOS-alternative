// SPDX-License-Identifier: GPL-2.0-or-later
// An alphabetical list of apps that changes in place, so the selection in the menu doesn't jump.
#pragma once

#include <QAbstractListModel>
#include <QVariant>
#include <qqmlregistration.h>

struct AppEntry {
    QString key;
    QString name;
    QVariant icon;
    bool attention = false;
    bool current = false;
    QString note; // what kind of search result it is
    int rank = 0; // lower ones come first; the rest is alphabetical
    bool operator==(const AppEntry &other) const
    {
        // Icons are left out: comparing them is slow and they follow the key.
        return key == other.key && name == other.name && attention == other.attention && current == other.current && note == other.note && rank == other.rank;
    }
};

class AppListModel : public QAbstractListModel
{
    Q_OBJECT
    Q_PROPERTY(int count READ count NOTIFY countChanged)
public:
    enum Role { KeyRole = Qt::UserRole + 1, NameRole, IconRole, AttentionRole, CurrentRole, NoteRole };
    using QAbstractListModel::QAbstractListModel;

    static void sort(QList<AppEntry> &entries);
    void update(QList<AppEntry> entries);
    const QList<AppEntry> &entries() const { return m_entries; }
    int count() const { return int(m_entries.size()); }
    // The app after (or before) this one, going round at the ends.
    QString neighbour(const QString &key, int step) const;

    int rowCount(const QModelIndex &parent = {}) const override;
    QVariant data(const QModelIndex &index, int role) const override;
    QHash<int, QByteArray> roleNames() const override;

Q_SIGNALS:
    void countChanged();

private:
    QList<AppEntry> m_entries;
};
