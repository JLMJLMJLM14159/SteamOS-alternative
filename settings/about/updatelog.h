// SPDX-License-Identifier: GPL-2.0-or-later
// Turns the updater's log into something you can follow: how far it is, what it's doing and what went wrong.
#pragma once

#include <QDateTime>
#include <QStringList>
#include <QVariantList>

class UpdateLog
{
public:
    void line(const QByteArray &line);

    bool isEmpty() const { return m_lines.isEmpty(); }
    int percent() const { return m_percent; }
    QString now() const { return m_now; } // "Downloading the new version"
    QString detail() const { return m_detail; } // "312 MB of 1.2 GB"
    QVariantList steps() const; // name, state (waiting, running, done or failed) and note
    QStringList lines() const { return m_lines; } // the log in plain words
    QStringList updated() const { return m_updated; } // apps, by ID
    QDateTime started() const { return m_started; }
    QString problem() const; // why it didn't work, or empty
    bool alreadyRunning() const { return m_alreadyRunning; } // another update was, so this one stopped

private:
    struct Step {
        const char *name;
        bool always; // the others only show up if there's something to do
        QString state = QStringLiteral("waiting");
        QString note;
    };
    Step *step(const QString &module);
    void run(Step *step);
    void add(const QString &text);
    void output(const QString &module, const QString &text);
    void raise(double percent) { m_percent = qBound(m_percent, int(percent), 100); }

    Step m_steps[4]{{"Vivid", true}, {"Apps", true}, {"Command-line tools", false}, {"Device firmware check", false}};
    QStringList m_lines, m_updated, m_failed, m_errors;
    QString m_now, m_detail, m_stopped;
    QDateTime m_started;
    int m_percent = 0;
    int m_runtimes = 0;
    bool m_alreadyRunning = false;
};
