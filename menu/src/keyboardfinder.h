// SPDX-License-Identifier: GPL-2.0-or-later
#pragma once

#include <QString>

// Reads the list the kernel keeps in /proc/bus/input/devices. handheld is for PCs with no keyboard of their own.
bool hasRealKeyboard(const QString &devices, bool handheld);
