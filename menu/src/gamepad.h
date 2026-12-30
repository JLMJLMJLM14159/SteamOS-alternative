// SPDX-License-Identifier: GPL-2.0-or-later
// While the menu is open, reads controllers directly and stops games from seeing them.
#pragma once

#include "gamepadmapper.h"

#include <QElapsedTimer>
#include <QObject>
#include <QTimer>
#include <memory>
#include <vector>

class QSocketNotifier;

class Gamepad : public QObject
{
    Q_OBJECT
public:
    explicit Gamepad(QObject *parent = nullptr);
    ~Gamepad() override;

    void takeOver();
    void giveBack();
    // Lets a controller move around the home screen even when Steam has it open in the background.
    void setHomeScreenShown(bool shown);

Q_SIGNALS:
    void action(GamepadMapper::Action action);

private:
    struct Pad {
        int fd = -1;
        bool grabbed = false;
        GamepadMapper mapper;
        std::unique_ptr<QSocketNotifier> notifier;
        ~Pad();
    };
    void openPads();
    void readPad(Pad *pad);
    void tick();
    void release();
    void setBigscreenSuppressed(bool suppressed);
    void report(Pad *pad, GamepadMapper::Action action);

    std::vector<std::unique_ptr<Pad>> m_pads;
    QTimer m_tick;
    QTimer m_repeat;
    QElapsedTimer m_since;
    QElapsedTimer m_lastAction;
    GamepadMapper::Action m_lastValue = GamepadMapper::Home;
    Pad *m_lastPad = nullptr;
    bool m_wanted = false;
    bool m_homeScreenShown = false;
};
