// SPDX-License-Identifier: GPL-2.0-or-later
#include "keyboardfinder.h"

#include <QStringList>

#include <linux/input-event-codes.h>

using namespace Qt::StringLiterals;

static bool hasKey(const QStringList &words, int key)
{
    // Groups of 64 keys in hexadecimal, highest first.
    const qsizetype index = words.size() - 1 - key / 64;
    return index >= 0 && (words[index].toULongLong(nullptr, 16) >> (key % 64)) & 1;
}

bool hasRealKeyboard(const QString &devices, bool handheld)
{
    const QStringList blocks = devices.split(u"\n\n"_s, Qt::SkipEmptyParts);
    for (const QString &block : blocks) {
        QString path;
        QStringList keys;
        const QStringList lines = block.split(u'\n');
        for (const QString &line : lines) {
            if (line.startsWith("S: Sysfs="_L1)) {
                path = line.mid(9);
            } else if (line.startsWith("B: KEY="_L1)) {
                keys = line.mid(7).split(u' ', Qt::SkipEmptyParts);
            }
        }
        // Made by a program, such as Steam's or a remote control app's.
        if (path.startsWith("/devices/virtual/input/"_L1)) {
            continue;
        }
        // Handhelds report a built-in keyboard that isn't there, for their extra buttons.
        if (handheld && path.contains("/i8042/"_L1)) {
            continue;
        }
        // Power buttons, mice and controllers only have a few of these.
        bool all = true;
        for (const int key : {KEY_Q, KEY_P, KEY_A, KEY_L, KEY_Z, KEY_M, KEY_1, KEY_0, KEY_SPACE, KEY_ENTER, KEY_BACKSPACE, KEY_LEFTSHIFT}) {
            all = all && hasKey(keys, key);
        }
        if (all && !hasKey(keys, BTN_SOUTH)) {
            return true;
        }
    }
    return false;
}
