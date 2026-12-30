// SPDX-License-Identifier: GPL-2.0-or-later
// Looks for a real keyboard, and stops the on-screen one popping up while there is one.
#pragma once

#include <KConfigWatcher>
#include <QFileSystemWatcher>
#include <QObject>
#include <QTimer>

class Keyboards : public QObject
{
    Q_OBJECT
public:
    explicit Keyboards(QObject *parent = nullptr);

    void start();

    Q_INVOKABLE void open(); // the on-screen one, whatever the setting says

private:
    void apply();
    void checkPutAway();

    QFileSystemWatcher m_devices;
    QTimer m_soon;
    QTimer m_byHand; // runs while it's open because someone asked for it
    KConfigWatcher::Ptr m_settings;
};
