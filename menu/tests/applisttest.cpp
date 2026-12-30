// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/applistmodel.h"

#include <QAbstractItemModelTester>
#include <QSignalSpy>
#include <QTest>

using namespace Qt::StringLiterals;

class AppListTest : public QObject
{
    Q_OBJECT
    static AppEntry app(const QString &name, bool attention = false)
    {
        return {name.toLower(), name, {}, attention, false};
    }
    static QStringList names(const AppListModel &model)
    {
        QStringList list;
        for (const AppEntry &entry : model.entries()) {
            list << entry.name;
        }
        return list;
    }

private Q_SLOTS:
    void orderIgnoresHowAppsWereOpened()
    {
        AppListModel model;
        QAbstractItemModelTester tester(&model);
        model.update({app(u"Minecraft"_s), app(u"chrome"_s), app(u"Discord"_s)});
        QCOMPARE(names(model), (QStringList{u"chrome"_s, u"Discord"_s, u"Minecraft"_s}));
        model.update({app(u"Discord"_s), app(u"Minecraft"_s), app(u"chrome"_s)});
        QCOMPARE(names(model), (QStringList{u"chrome"_s, u"Discord"_s, u"Minecraft"_s}));
    }
    void switchingGoesRound()
    {
        AppListModel model;
        QCOMPARE(model.neighbour(u"x"_s, 1), QString());
        model.update({app(u"Minecraft"_s), app(u"Chrome"_s), app(u"Discord"_s)});
        QCOMPARE(model.neighbour(u"chrome"_s, 1), u"discord"_s);
        QCOMPARE(model.neighbour(u"discord"_s, 1), u"minecraft"_s);
        QCOMPARE(model.neighbour(u"minecraft"_s, 1), u"chrome"_s);
        QCOMPARE(model.neighbour(u"chrome"_s, -1), u"minecraft"_s);
        QCOMPARE(model.neighbour(u"home screen"_s, 1), u"chrome"_s);
    }
    void rowsChangeInPlace()
    {
        AppListModel model;
        QAbstractItemModelTester tester(&model);
        model.update({app(u"A"_s), app(u"C"_s), app(u"D"_s)});
        QSignalSpy changed(&model, &AppListModel::dataChanged), reset(&model, &AppListModel::modelReset);
        QSignalSpy removed(&model, &AppListModel::rowsRemoved), inserted(&model, &AppListModel::rowsInserted);
        model.update({app(u"A"_s), app(u"B"_s), app(u"D"_s, true)});
        QCOMPARE(names(model), (QStringList{u"A"_s, u"B"_s, u"D"_s}));
        QCOMPARE(changed.size(), 1);
        QCOMPARE(removed.size(), 1);
        QCOMPARE(inserted.size(), 1);
        QCOMPARE(reset.size(), 0);
    }
    void sameNameAndRenames()
    {
        AppListModel model;
        QAbstractItemModelTester tester(&model);
        model.update({{u"2"_s, u"Game"_s}, {u"1"_s, u"Game"_s}});
        QCOMPARE(model.neighbour(u"1"_s, 1), u"2"_s);
        model.update({{u"1"_s, u"Zebra"_s}, {u"2"_s, u"Game"_s}});
        QCOMPARE(names(model), (QStringList{u"Game"_s, u"Zebra"_s}));
        model.update({{u"1"_s, u"Aardvark"_s}, {u"2"_s, u"Game"_s}});
        QCOMPARE(names(model), (QStringList{u"Aardvark"_s, u"Game"_s}));
    }
};

QTEST_GUILESS_MAIN(AppListTest)
#include "applisttest.moc"
