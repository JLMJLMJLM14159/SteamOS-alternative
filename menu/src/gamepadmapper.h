// SPDX-License-Identifier: GPL-2.0-or-later
// Turns raw controller events into menu actions. Kept free of hardware access so it can be tested.
#pragma once

#include <QSet>
#include <linux/input.h>
#include <optional>

class GamepadMapper
{
public:
    enum Action { Up, Down, Left, Right, Accept, Back, Home, Pin, Search, PreviousTab, NextTab };

    // Sony's controllers call the top button "north"; on Xbox ones that name means X, on the left.
    void setNorthOnTop(bool top) { m_northOnTop = top; }
    void setAxisRange(int code, int minimum, int maximum);
    // Returns an action when a button goes down or a stick is pushed far enough.
    std::optional<Action> handle(const input_event &event);
    // The direction being held, for auto-repeat.
    std::optional<Action> heldDirection() const;
    // True when nothing is pressed. The game must see every release before we take over.
    bool isIdle() const;
    void setPressed(int code, bool pressed);

private:
    struct Axis {
        int minimum = -32768;
        int maximum = 32767;
        int direction = 0;
    };
    std::optional<Action> moveAxis(Axis &axis, int value, bool stick, Action negative, Action positive);

    bool m_northOnTop = false;
    QSet<int> m_pressed;
    Axis m_stickX, m_stickY, m_hatX{-1, 1}, m_hatY{-1, 1};
    std::optional<Action> m_held;
};
