// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/gamepadmapper.h"

#include <QTest>

class GamepadTest : public QObject
{
    Q_OBJECT
    using M = GamepadMapper;
    static std::optional<M::Action> send(M &m, int type, int code, int value)
    {
        input_event event = {};
        event.type = type;
        event.code = code;
        event.value = value;
        return m.handle(event);
    }

private Q_SLOTS:
    void buttons()
    {
        M m;
        QCOMPARE(send(m, EV_KEY, BTN_SOUTH, 1), M::Accept);
        QVERIFY(!m.isIdle());
        QVERIFY(!send(m, EV_KEY, BTN_SOUTH, 2));
        QVERIFY(!send(m, EV_KEY, BTN_SOUTH, 0));
        QVERIFY(m.isIdle());
        QCOMPARE(send(m, EV_KEY, BTN_EAST, 1), M::Back);
        QCOMPARE(send(m, EV_KEY, BTN_MODE, 1), M::Home);
        QVERIFY(!send(m, EV_KEY, BTN_THUMBL, 1));
    }
    void topAndLeftButtons()
    {
        GamepadMapper pad;
        const auto press = [&](int code) {
            input_event event = {};
            event.type = EV_KEY;
            event.code = code;
            event.value = 1;
            return pad.handle(event);
        };
        QCOMPARE(press(BTN_X), GamepadMapper::Pin);
        QCOMPARE(press(BTN_Y), GamepadMapper::Search);
        pad.setNorthOnTop(true); // Sony: triangle on top, square on the left
        QCOMPARE(press(BTN_NORTH), GamepadMapper::Search);
        QCOMPARE(press(BTN_WEST), GamepadMapper::Pin);
        QCOMPARE(press(BTN_TL), GamepadMapper::PreviousTab);
        QCOMPARE(press(BTN_TR), GamepadMapper::NextTab);
    }
    void stickMovesOncePerPush()
    {
        M m;
        QVERIFY(!send(m, EV_ABS, ABS_Y, 9000)); // small wobble
        QCOMPARE(send(m, EV_ABS, ABS_Y, 25000), M::Down);
        QVERIFY(!send(m, EV_ABS, ABS_Y, 32767));
        QVERIFY(!send(m, EV_ABS, ABS_Y, 17000)); // shaky, still pushed
        QCOMPARE(m.heldDirection(), M::Down);
        QVERIFY(!send(m, EV_ABS, ABS_Y, 0));
        QVERIFY(!m.heldDirection());
        QCOMPARE(send(m, EV_ABS, ABS_Y, -32768), M::Up);
    }
    void playStationStickRange()
    {
        M m;
        m.setAxisRange(ABS_X, 0, 255);
        QVERIFY(!send(m, EV_ABS, ABS_X, 128));
        QCOMPARE(send(m, EV_ABS, ABS_X, 0), M::Left);
        QVERIFY(!send(m, EV_ABS, ABS_X, 127));
        QCOMPARE(send(m, EV_ABS, ABS_X, 255), M::Right);
    }
    void bothKindsOfDpad()
    {
        M m;
        QCOMPARE(send(m, EV_ABS, ABS_HAT0X, 1), M::Right);
        QVERIFY(!m.isIdle());
        send(m, EV_ABS, ABS_HAT0X, 0);
        QVERIFY(m.isIdle());
        QCOMPARE(send(m, EV_KEY, BTN_DPAD_UP, 1), M::Up);
        QCOMPARE(m.heldDirection(), M::Up);
        send(m, EV_KEY, BTN_DPAD_UP, 0);
        QVERIFY(!m.heldDirection());
    }
};

QTEST_GUILESS_MAIN(GamepadTest)
#include "gamepadtest.moc"
