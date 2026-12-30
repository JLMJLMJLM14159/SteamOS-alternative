// SPDX-License-Identifier: GPL-2.0-or-later
#include "../src/keyboardfinder.h"

#include <QTest>

using namespace Qt::StringLiterals;

class KeyboardTest : public QObject
{
    Q_OBJECT
    static QString device(const QString &path, const QString &keys)
    {
        return u"I: Bus=0003\nN: Name=\"Something\"\nS: Sysfs=%1\nB: EV=120013\nB: KEY=%2\n\n"_s.arg(path, keys);
    }
    const QString full = u"1000000000007 ff9f207ac14057ff febeffdfffefffff fffffffffffffffe"_s;
    const QString power = u"10000000000000 0"_s;
    const QString mouse = u"1f0000 0 0 0 0"_s;
    const QString pad = u"7cdb000000000000 0 0 0 0"_s;

private Q_SLOTS:
    void nothing() { QVERIFY(!hasRealKeyboard(QString(), false)); }
    void smallThings()
    {
        QVERIFY(!hasRealKeyboard(device(u"/devices/LNXSYSTM:00/LNXPWRBN:00/input/input0"_s, power) + device(u"/devices/pci0/usb1/input/input4"_s, mouse)
                                     + device(u"/devices/pci0/usb1/input/input5"_s, pad), false));
    }
    void usbAndLaptop()
    {
        QVERIFY(hasRealKeyboard(device(u"/devices/pci0/usb1/input/input4"_s, mouse) + device(u"/devices/pci0/usb1/input/input6"_s, full), false));
        QVERIFY(hasRealKeyboard(device(u"/devices/platform/i8042/serio0/input/input3"_s, full), false));
    }
    void bluetooth() { QVERIFY(hasRealKeyboard(device(u"/devices/virtual/misc/uhid/0005:046D:B342.0004/input/input20"_s, full), false)); }
    void madeByPrograms() { QVERIFY(!hasRealKeyboard(device(u"/devices/virtual/input/input30"_s, full), false)); }
    void handheld()
    {
        const QString builtIn = device(u"/devices/platform/i8042/serio0/input/input3"_s, full);
        QVERIFY(!hasRealKeyboard(builtIn, true));
        QVERIFY(hasRealKeyboard(builtIn + device(u"/devices/pci0/usb1/input/input6"_s, full), true));
    }
};

QTEST_GUILESS_MAIN(KeyboardTest)
#include "keyboardtest.moc"
