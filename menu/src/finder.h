// SPDX-License-Identifier: GPL-2.0-or-later
// Search results that aren't apps: sums, settings and your files.
#pragma once

#include "applistmodel.h"

#include <QDateTime>
#include <QElapsedTimer>
#include <QObject>

struct FoundFile {
    QString path;
    QString name;
    QDateTime changed;
    bool folder = false;
};
struct FoundSetting {
    QString key; // starts with ":page:" for the TV settings, or ":kde:" for KDE's own
    QString name;
    QString icon;
    QStringList words;
};

class Finder : public QObject
{
    Q_OBJECT
public:
    using QObject::QObject;

    static QString sum(const QString &text); // the answer, or nothing if it isn't a sum
    static QList<FoundFile> scan(const QString &folder, int most = 40000);
    static QList<FoundFile> matching(const QList<FoundFile> &files, const QString &search, int most);

    void setSettings(const QList<FoundSetting> &settings) { m_settings = settings; }
    void setHome(const QString &folder) { m_home = folder; }
    void search(const QString &text);

Q_SIGNALS:
    void found(const QList<AppEntry> &results);

private:
    QList<AppEntry> results() const;

    QList<FoundSetting> m_settings;
    QList<FoundFile> m_files;
    QString m_home;
    QString m_text;
    QElapsedTimer m_scanned;
    bool m_scanning = false;
};
