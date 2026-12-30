// SPDX-License-Identifier: GPL-2.0-or-later
// Captures the screen and passes it to the Screenshot app without writing it to disk.
#pragma once

#include <functional>

class QObject;

void takeScreenshot(QObject *owner, std::function<void()> handedOver);
