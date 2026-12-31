// SPDX-License-Identifier: GPL-2.0-or-later
#include "updatelog.h"

#include <QTest>

using namespace Qt::StringLiterals;

// What the updater writes
static const char *const s_samples[] = {
    "Starting uupd-manual.service - Universal Blue Update Oneshot Service...\n"
    "{\"time\":\"2026-12-31T10:00:00.5Z\",\"level\":\"INFO\",\"msg\":\"Updating\",\"module\":\"system\",\"status\":\"starting\",\"title\":\"System\",\"description\":\"System Update\",\"progress\":0,\"total\":5,\"step_progress\":0,\"overall\":0}\n"
    "{\"time\":\"2026-12-31T10:00:05Z\",\"level\":\"INFO\",\"msg\":\"Updating\",\"module\":\"system\",\"status\":\"running\",\"title\":\"System\",\"description\":\"Downloading\",\"progress\":0,\"total\":5,\"step_progress\":40,\"overall\":8}\n"
    "{\"time\":\"2026-12-31T10:00:05Z\",\"level\":\"INFO\",\"msg\":\"Command output\",\"module\":\"system\",\"status\":\"running\",\"output\":\"{\\\"type\\\":\\\"ProgressBytes\\\",\\\"task\\\":\\\"pulling\\\",\\\"bytes\\\":600000000,\\\"bytesTotal\\\":1200000000,\\\"steps\\\":3,\\\"stepsTotal\\\":9}\"}\n",

    "{\"msg\":\"Updating\",\"module\":\"system\",\"status\":\"running\",\"description\":\"Deploying\",\"step_progress\":95}\n"
    "{\"msg\":\"System module has completed.\",\"module\":\"system\",\"status\":\"finished\",\"exit_code\":0,\"output\":\"System module has completed.\"}\n",

    "{\"msg\":\"Updating\",\"module\":\"flatpak\",\"status\":\"starting\",\"description\":\"System Apps\",\"step_progress\":100}\n"
    "{\"msg\":\"Command output\",\"module\":\"flatpak\",\"output\":\"Updating app/org.mozilla.firefox/x86_64/stable\"}\n"
    "{\"msg\":\"Command output\",\"module\":\"flatpak\",\"output\":\"Updating runtime/org.kde.Platform/x86_64/6.10\"}\n",

    "{\"msg\":\"Flatpak module has completed.\",\"module\":\"flatpak\",\"status\":\"finished\",\"exit_code\":0}\n"
    "{\"msg\":\"Updates Completed Successfully\"}\n",

    "{\"level\":\"ERROR\",\"msg\":\"System module has failed.\",\"module\":\"system\",\"status\":\"finished\",\"exit_code\":1}\n"
    "{\"level\":\"ERROR\",\"msg\":\"module_fail\",\"module\":\"system\",\"status\":\"failed\",\"exit_code\":1,\"output\":\"error: dial tcp: lookup ghcr.io: no such host\"}\n"
    "{\"level\":\"ERROR\",\"msg\":\"Updates finished with errors!\"}\n",

    "{\"msg\":\"Flatpak module has completed.\",\"module\":\"flatpak\",\"status\":\"finished\",\"exit_code\":0}\n"
    "{\"msg\":\"module_fail\",\"module\":\"flatpak\",\"output\":\"Error: No space left on device\"}\n",
};

class UpdateLogTest : public QObject
{
    Q_OBJECT
    static void feed(UpdateLog &log, const char *lines)
    {
        for (const QByteArray &line : QByteArray(lines).split('\n')) {
            log.line(line);
        }
    }
    static QString states(const UpdateLog &log)
    {
        QStringList list;
        for (const QVariant &step : log.steps()) {
            list << step.toMap().value(u"state"_s).toString();
        }
        return list.join(u' ');
    }

private Q_SLOTS:
    void initTestCase() { QLocale::setDefault(QLocale::c()); }
    void wholeUpdate()
    {
        UpdateLog log;
        QCOMPARE(states(log), u"waiting waiting"_s);
        feed(log, s_samples[0]);
        QCOMPARE(states(log), u"running waiting"_s);
        QCOMPARE(log.percent(), 32);
        QCOMPARE(log.now(), u"Downloading the new version"_s);
        QCOMPARE(log.detail(), u"600.0 MB of 1.2 GB"_s);
        QVERIFY(log.started().isValid());
        feed(log, s_samples[1]);
        QCOMPARE(log.percent(), 80);
        QCOMPARE(log.detail(), QString());
        feed(log, s_samples[2]);
        QCOMPARE(log.updated(), QStringList{u"org.mozilla.firefox"_s});
        QCOMPARE(states(log), u"done running"_s);
        const int before = log.percent();
        QVERIFY(before > 80 && before < 97);
        feed(log, s_samples[3]);
        QCOMPARE(states(log), u"done done"_s);
        QCOMPARE(log.percent(), 100);
        QVERIFY(log.problem().isEmpty());
    }
    void failures()
    {
        UpdateLog log;
        feed(log, s_samples[4]);
        QVERIFY(log.problem().contains("Vivid"_L1) && log.problem().contains("internet"_L1));
        QVERIFY(log.lines().join(u'\n').contains("no such host"_L1));
        UpdateLog full;
        // The apps step says it completed, then lists what failed.
        feed(full, s_samples[5]);
        QCOMPARE(states(full), u"waiting failed"_s);
        QVERIFY(full.problem().contains("full"_L1));
    }
    void other()
    {
        UpdateLog log;
        feed(log, "nonsense\n{}\n[1]\n{\"msg\":5}\n{\"msg\":\"An update is already in progress. Please wait for it to complete.\"}");
        QVERIFY(log.alreadyRunning());
        QVERIFY(log.problem().isEmpty());
        UpdateLog metered;
        feed(metered, "{\"msg\":\"Skipping updates, network is metered\"}");
        QVERIFY(!metered.problem().isEmpty());
    }
};

QTEST_GUILESS_MAIN(UpdateLogTest)
#include "updatelogtest.moc"
