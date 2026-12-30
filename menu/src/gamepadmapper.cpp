// SPDX-License-Identifier: GPL-2.0-or-later
#include "gamepadmapper.h"

void GamepadMapper::setAxisRange(int code, int minimum, int maximum)
{
    if (maximum <= minimum) {
        return;
    }
    if (code == ABS_X) {
        m_stickX = {minimum, maximum};
    } else if (code == ABS_Y) {
        m_stickY = {minimum, maximum};
    }
}

void GamepadMapper::setPressed(int code, bool pressed)
{
    pressed ? (void)m_pressed.insert(code) : (void)m_pressed.remove(code);
}

std::optional<GamepadMapper::Action> GamepadMapper::moveAxis(Axis &axis, int value, bool stick, Action negative, Action positive)
{
    const double middle = (double(axis.minimum) + axis.maximum) / 2;
    const double position = (value - middle) / ((double(axis.maximum) - axis.minimum) / 2);
    // Let go at a lower point than it takes to push, so a shaky stick doesn't move twice.
    const double limit = !stick ? 0.5 : axis.direction ? 0.4 : 0.6;
    const int direction = position <= -limit ? -1 : position >= limit ? 1 : 0;
    if (direction == axis.direction) {
        return {};
    }
    axis.direction = direction;
    const auto other = [this]() -> std::optional<Action> {
        for (const auto &[a, n, p] : {std::tuple{&m_stickY, Up, Down}, {&m_hatY, Up, Down}, {&m_stickX, Left, Right}, {&m_hatX, Left, Right}}) {
            if (a->direction) {
                return a->direction < 0 ? n : p;
            }
        }
        return {};
    };
    if (!direction) {
        m_held = other();
        return {};
    }
    m_held = direction < 0 ? negative : positive;
    return m_held;
}

std::optional<GamepadMapper::Action> GamepadMapper::handle(const input_event &event)
{
    if (event.type == EV_ABS) {
        switch (event.code) {
        case ABS_X:
            return moveAxis(m_stickX, event.value, true, Left, Right);
        case ABS_Y:
            return moveAxis(m_stickY, event.value, true, Up, Down);
        case ABS_HAT0X:
            return moveAxis(m_hatX, event.value, false, Left, Right);
        case ABS_HAT0Y:
            return moveAxis(m_hatY, event.value, false, Up, Down);
        }
        return {};
    }
    if (event.type != EV_KEY || event.value == 2) {
        return {};
    }
    const bool pressed = event.value;
    setPressed(event.code, pressed);
    const auto direction = [&](Action action) -> std::optional<Action> {
        m_held = pressed ? std::optional(action) : std::nullopt;
        return m_held;
    };
    switch (event.code) {
    case BTN_DPAD_UP:
        return direction(Up);
    case BTN_DPAD_DOWN:
        return direction(Down);
    case BTN_DPAD_LEFT:
        return direction(Left);
    case BTN_DPAD_RIGHT:
        return direction(Right);
    }
    if (!pressed) {
        return {};
    }
    switch (event.code) {
    case BTN_SOUTH:
        return Accept;
    case BTN_EAST:
        return Back;
    case BTN_NORTH:
        return m_northOnTop ? Search : Pin;
    case BTN_WEST:
        return m_northOnTop ? Pin : Search;
    case BTN_TL:
        return PreviousTab;
    case BTN_TR:
        return NextTab;
    case BTN_MODE:
        return Home;
    }
    return {};
}

std::optional<GamepadMapper::Action> GamepadMapper::heldDirection() const
{
    return m_held;
}

bool GamepadMapper::isIdle() const
{
    return m_pressed.isEmpty() && !m_stickX.direction && !m_stickY.direction && !m_hatX.direction && !m_hatY.direction;
}
