// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/finder.h"

#include <QDir>
#include <QSignalSpy>
#include <QTemporaryDir>
#include <QTest>

using namespace Qt::StringLiterals;

class FinderTest : public QObject
{
    Q_OBJECT
private Q_SLOTS:
    void sums_data()
    {
        QTest::addColumn<QString>("text");
        QTest::addColumn<QString>("answer");
        const auto row = [](const char *text, const char *answer) { QTest::newRow(text) << QString::fromUtf8(text) << QString::fromUtf8(answer); };
        row("64*27", "1728");
        row("64 x 27", "1728");
        row("64×27", "1728");
        row("0.1+0.2", "0.3");
        row("1.05*2", "2.1");
        row("010+1", "11");
        row("2^10", "1024");
        row("(3+4)*2", "14");
        row("5 - -3", "8");
        row("1,000/8", "125");
        row("15% of 80", "12");
        row("1000000*1000", "1000000000");
        for (const char *text : {"", "64", "-5", "7-zip", "1/0", "1//2", "2*", "(", "x", "firefox", "1/*2*/+3", "a=1+1", "...", "+"}) {
            row(text, "");
        }
    }
    void sums()
    {
        QFETCH(QString, text);
        QTEST(Finder::sum(text), "answer");
    }
    void files()
    {
        QTemporaryDir home;
        const auto make = [&](const QString &path) {
            QDir(home.path()).mkpath(QFileInfo(path).path());
            QFile file(home.filePath(path));
            QVERIFY(file.open(QIODevice::WriteOnly));
        };
        make(u"Documents/school/Maths homework.pdf"_s);
        make(u"Downloads/my homework.txt"_s);
        make(u".hidden/homework.txt"_s);
        QFile::link(home.path(), home.filePath(u"loop homework"_s)); // must not go round for ever
        const QList<FoundFile> files = Finder::scan(home.path());
        QCOMPARE(files.size(), 5);
        QStringList names;
        for (const FoundFile &file : Finder::matching(files, u"homework MATHS"_s, 10)) {
            names << file.name;
        }
        QCOMPARE(names, QStringList{u"Maths homework.pdf"_s});
        QCOMPARE(Finder::matching(files, u"my"_s, 10).first().name, u"my homework.txt"_s);
        QCOMPARE(Finder::matching(files, u"homework"_s, 1).size(), 1);
        QVERIFY(Finder::matching(files, u"h"_s, 10).isEmpty());
        QVERIFY(Finder::matching(files, u" "_s, 10).isEmpty());
    }
    void order()
    {
        Finder finder;
        finder.setSettings({{u":page:a"_s, u"Bluetooth"_s, {}, {u"headphones"_s}}, {u":kde:b"_s, u"Mouse"_s, {}, {}}});
        QList<AppEntry> last;
        connect(&finder, &Finder::found, this, [&](const QList<AppEntry> &found) { last = found; });
        finder.search(u"head"_s);
        QCOMPARE(last.size(), 1);
        QCOMPARE(last.first().key, u":page:a"_s);
        QVERIFY(last.first().rank > 0); // after apps
        finder.search(u"1+1"_s);
        QCOMPARE(last.size(), 1);
        QVERIFY(last.first().rank < 0); // before apps
        finder.search({});
        QVERIFY(last.isEmpty());
    }
};

QTEST_GUILESS_MAIN(FinderTest)
#include "findertest.moc"
