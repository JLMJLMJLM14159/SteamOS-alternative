// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/catalog.h"

#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class CatalogTest : public QObject
{
    Q_OBJECT
    static QList<CatalogApp> apps()
    {
        return {{u"steam"_s, u"Steam"_s, {}, {u"Network"_s, u"Game"_s}, {u"valve"_s}},
                {u"chrome"_s, u"Google Chrome"_s, {}, {u"Network"_s}, {u"browser"_s}},
                {u"odd"_s, u"Odd"_s, {}, {u"X-Something"_s}, {}},
                {u"minecraft"_s, u"Minecraft"_s, {}, {u"Game"_s}, {}}};
    }
    static QStringList shown(Catalog &catalog)
    {
        QStringList names;
        for (const AppEntry &entry : catalog.apps()->entries()) {
            names << entry.name;
        }
        return names;
    }

private Q_SLOTS:
    void onlyTabsWithApps()
    {
        Catalog catalog;
        catalog.setApps(apps());
        QCOMPARE(catalog.tabs(), (QStringList{u"All"_s, u"Games"_s, u"Internet"_s, u"Other"_s}));
        QCOMPARE(shown(catalog), (QStringList{u"Google Chrome"_s, u"Minecraft"_s, u"Odd"_s, u"Steam"_s}));
    }
    void inEveryTabThatFits()
    {
        Catalog catalog;
        catalog.setApps(apps());
        catalog.stepTab(1);
        QCOMPARE(shown(catalog), (QStringList{u"Minecraft"_s, u"Steam"_s}));
        catalog.stepTab(1);
        QCOMPARE(shown(catalog), (QStringList{u"Google Chrome"_s, u"Steam"_s}));
        catalog.stepTab(9);
        QCOMPARE(catalog.tab(), u"Other"_s);
        catalog.stepTab(-9);
        QCOMPARE(catalog.tab(), u"All"_s);
    }
    void searchLooksEverywhere()
    {
        Catalog catalog;
        catalog.setApps(apps());
        catalog.setTab(u"Games"_s);
        catalog.setSearch(u"chr goo"_s);
        QCOMPARE(shown(catalog), QStringList{u"Google Chrome"_s});
        catalog.setSearch(u"BROWS"_s);
        QCOMPARE(shown(catalog), QStringList{u"Google Chrome"_s});
        catalog.setSearch(u"nothing"_s);
        QVERIFY(shown(catalog).isEmpty());
        catalog.setTab(u"Games"_s); // the same tab, but it ends the search
        QCOMPARE(shown(catalog), (QStringList{u"Minecraft"_s, u"Steam"_s}));
    }
    void lostTabGoesBackToAll()
    {
        Catalog catalog;
        catalog.setApps(apps());
        catalog.setTab(u"Other"_s);
        catalog.setApps({apps().first()});
        QCOMPARE(catalog.tab(), u"All"_s);
    }
    void pins()
    {
        Catalog catalog;
        QSignalSpy edited(&catalog, &Catalog::pinsEdited);
        catalog.setApps(apps());
        catalog.setPinnedKeys({u"steam"_s, u"gone"_s, u"chrome"_s});
        QCOMPARE(edited.count(), 0);
        QCOMPARE(catalog.pinned().size(), 2);
        QCOMPARE(catalog.pinned().first().toMap().value(u"name"_s), u"Steam"_s);
        QVERIFY(catalog.togglePin(u"steam"_s));
        QVERIFY(!catalog.isPinned(u"steam"_s));
        QCOMPARE(catalog.pinnedKeys(), (QStringList{u"gone"_s, u"chrome"_s}));
        QCOMPARE(edited.count(), 1);
    }
    void fullRow()
    {
        QList<CatalogApp> many;
        for (int i = 0; i < 9; ++i) {
            many << CatalogApp{QString::number(i), QString::number(i), {}, {}, {}};
        }
        Catalog catalog;
        catalog.setApps(many);
        for (int i = 0; i < Catalog::MostPinned; ++i) {
            QVERIFY(catalog.togglePin(QString::number(i)));
        }
        QVERIFY(!catalog.togglePin(u"8"_s));
        QVERIFY(catalog.togglePin(u"0"_s));
        QVERIFY(catalog.togglePin(u"8"_s));
    }
};

QTEST_GUILESS_MAIN(CatalogTest)
#include "catalogtest.moc"
