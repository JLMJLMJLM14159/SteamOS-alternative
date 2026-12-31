// SPDX-License-Identifier: GPL-2.0-or-later
#include "updatelog.h"

#include <QJsonDocument>
#include <QJsonObject>
#include <QLocale>
#include <QRegularExpression>

using namespace Qt::StringLiterals;

// The system download is nearly always the slow part, so it gets most of the bar.
static constexpr double s_system = 80, s_apps = 97;

UpdateLog::Step *UpdateLog::step(const QString &module)
{
    if (module == "system"_L1) {
        return &m_steps[0];
    }
    if (module == "flatpak"_L1) {
        return &m_steps[1];
    }
    if (module == "brew"_L1 || module == "distrobox"_L1) {
        return &m_steps[2];
    }
    return module == "firmware"_L1 ? &m_steps[3] : nullptr;
}

void UpdateLog::run(Step *step)
{
    if (step->state == "waiting"_L1) {
        step->state = u"running"_s;
        m_detail.clear();
    }
    // It works through them in order.
    raise(step == &m_steps[0] ? 1 : step == &m_steps[1] || step == &m_steps[2] ? s_system : s_apps);
}

void UpdateLog::add(const QString &text)
{
    if (!text.isEmpty() && (m_lines.isEmpty() || m_lines.last() != text)) {
        m_lines << text;
        if (m_lines.size() > 500) {
            m_lines.removeFirst();
        }
    }
}

void UpdateLog::output(const QString &module, const QString &text)
{
    if (module == "system"_L1) {
        const QJsonObject progress = QJsonDocument::fromJson(text.toUtf8()).object();
        if (progress.isEmpty()) {
            add(text);
            return;
        }
        const qint64 bytes = progress.value("bytes"_L1).toInteger(), total = progress.value("bytesTotal"_L1).toInteger();
        if (progress.value("task"_L1).toString() == "pulling"_L1 && total > 0) {
            m_detail = u"%1 of %2"_s.arg(QLocale().formattedDataSize(qMin(bytes, total), 1, QLocale::DataSizeSIFormat), QLocale().formattedDataSize(total, 1, QLocale::DataSizeSIFormat));
            add(u"Downloaded "_s + m_detail);
        } else {
            m_detail.clear();
        }
        return;
    }
    add(text);
    if (module != "flatpak"_L1) {
        return;
    }
    static const QRegularExpression change(u"^(?:Installing|Updating) (?:(app|runtime)/)?([^/\\s]+)"_s);
    if (const auto match = change.match(text); match.hasMatch()) {
        // Shared parts are what apps are built on. Nobody knows those by name.
        if (match.captured(1) == "runtime"_L1) {
            m_steps[1].note = u"Shared parts"_s;
            m_detail = m_steps[1].note;
            ++m_runtimes;
        } else {
            m_detail = match.captured(2);
            if (!m_updated.contains(m_detail)) {
                m_updated << m_detail;
            }
        }
        // How many there are isn't known, so this only creeps along.
        raise(s_system + (s_apps - s_system) * (1 - 1.0 / (1 + (m_updated.size() + m_runtimes) / 4.0)));
    }
}

void UpdateLog::line(const QByteArray &line)
{
    const QJsonObject entry = QJsonDocument::fromJson(line).object();
    const QString message = entry.value("msg"_L1).toString();
    if (message.isEmpty()) {
        return; // the system's own lines about the updater starting
    }
    if (!m_started.isValid()) {
        m_started = QDateTime::fromString(entry.value("time"_L1).toString(), Qt::ISODate);
    }
    const QString module = entry.value("module"_L1).toString(), state = entry.value("status"_L1).toString(), text = entry.value("output"_L1).toString().trimmed();
    Step *const current = step(module);

    if (message == "Updating"_L1 && current) {
        run(current);
        if (current == &m_steps[0]) {
            const QString stage = entry.value("description"_L1).toString();
            const QString previous = m_now;
            m_now = stage == "Downloading"_L1 ? u"Downloading the new version"_s
                : stage == "Importing"_L1     ? u"Unpacking the new version"_s
                : stage == "Deploying"_L1     ? u"Installing the new version"_s
                                              : u"Checking for a new version"_s;
            if (m_now != previous) {
                m_detail.clear();
                add(m_now);
            }
            raise(entry.value("step_progress"_L1).toDouble() * s_system / 100);
        } else {
            m_now = current == &m_steps[1] ? u"Updating your apps"_s : u"Updating command-line tools"_s;
            add(m_now);
        }
    } else if (message == "Command output"_L1) {
        output(module, text);
    } else if (state == "finished"_L1 && current) {
        const bool failed = entry.value("exit_code"_L1).toInt() != 0;
        if (current->state != "failed"_L1) {
            current->state = failed ? u"failed"_s : u"done"_s;
        }
        current->note.clear();
        m_detail.clear();
        raise(current == &m_steps[0] ? s_system : current == &m_steps[1] ? s_apps : 0);
        add(QString::fromLatin1(current->name) + (failed ? u": didn't work"_s : u": done"_s));
    } else if (message == "module_fail"_L1) {
        // Apps finish as a step even when one of them couldn't be updated.
        if (current) {
            current->state = u"failed"_s;
            const QString name = QString::fromLatin1(current->name);
            if (!m_failed.contains(name)) {
                m_failed << name;
            }
        }
        m_errors << text;
        for (const QString &part : text.split(u'\n')) {
            add(part.trimmed());
        }
    } else if (message.startsWith("An update is already in progress"_L1)) {
        m_alreadyRunning = true;
    } else if (message.contains("network is metered"_L1)) {
        m_stopped = u"It was skipped, because this connection is set as limited."_s;
    } else if (message.startsWith("Hardware checks failed"_L1)) {
        m_stopped = u"It was skipped. The battery may be too low, or the computer too busy."_s;
        add(entry.value("error"_L1).toString());
    } else if (message.startsWith("Updates Completed"_L1)) {
        m_now = u"Finished"_s;
        m_percent = 100;
    } else if (entry.value("level"_L1).toString() == "ERROR"_L1) {
        const QString reason = entry.value("error"_L1).toString();
        add(reason.isEmpty() ? message : message + u": "_s + reason);
    }
}

QVariantList UpdateLog::steps() const
{
    QVariantList list;
    for (const Step &step : m_steps) {
        if (step.always || step.state != "waiting"_L1) {
            list << QVariantMap{{u"name"_s, QString::fromLatin1(step.name)}, {u"state"_s, step.state}, {u"note"_s, step.note}};
        }
    }
    return list;
}

QString UpdateLog::problem() const
{
    if (!m_stopped.isEmpty()) {
        return m_stopped;
    }
    if (m_failed.isEmpty()) {
        return {};
    }
    const QString what = u"Couldn't update: "_s + m_failed.join(u", "_s) + u". "_s;
    const QString errors = m_errors.join(u'\n');
    static const QRegularExpression space(u"no space left|not enough (disk )?space|insufficient.*space"_s, QRegularExpression::CaseInsensitiveOption);
    static const QRegularExpression network(u"resolv|network is unreachable|no route to host|timed? ?out|connection (refused|reset)|dial tcp|could not connect"_s,
                                            QRegularExpression::CaseInsensitiveOption);
    if (space.match(errors).hasMatch()) {
        return what + u"The drive is full. Free some space and try again."_s;
    }
    if (network.match(errors).hasMatch()) {
        return what + u"The internet dropped out. Check it and try again."_s;
    }
    return what + u"Try again later. The details below say why."_s;
}
