// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    id: root
    title: "Sleep & Lock"

    readonly property var times: [["Never", 0], ["1 minute", 1], ["2 minutes", 2], ["5 minutes", 5], ["10 minutes", 10], ["15 minutes", 15], ["30 minutes", 30], ["1 hour", 60]]

    Bigscreen.SwitchDelegate {
        text: "Always stay awake"
        description: "The screen never turns off or sleeps by itself. Turn this off to use the times below"
        checked: kcm.stayAwake
        onToggled: kcm.stayAwake = checked
    }
    SettingsHeading { text: "Plugged in" }
    SettingsChoice { enabled: !kcm.stayAwake; text: "Turn the screen off after"; options: root.times; value: kcm.screenOff("AC"); onPicked: value => kcm.setScreenOff("AC", value) }
    SettingsChoice { enabled: !kcm.stayAwake; text: "Sleep after"; options: root.times; value: kcm.sleepAfter("AC"); onPicked: value => kcm.setSleepAfter("AC", value) }
    SettingsHeading { text: "On battery" }
    SettingsChoice { enabled: !kcm.stayAwake; text: "Turn the screen off after"; options: root.times; value: kcm.screenOff("Battery"); onPicked: value => kcm.setScreenOff("Battery", value) }
    SettingsChoice { enabled: !kcm.stayAwake; text: "Sleep after"; options: root.times; value: kcm.sleepAfter("Battery"); onPicked: value => kcm.setSleepAfter("Battery", value) }
    SettingsHeading { text: "Buttons and lid" }
    SettingsChoice {
        text: "Closing the lid"
        options: [["Sleep", 1], ["Hibernate, if set up", 2], ["Turn the screen off", 64], ["Lock", 32], ["Shut down", 8], ["Do nothing", 0]]
        value: kcm.lidAction
        onPicked: value => kcm.lidAction = value
    }
    SettingsChoice {
        text: "Pressing the power button"
        options: [["Ask what to do", 16], ["Sleep", 1], ["Hibernate, if set up", 2], ["Turn the screen off", 64], ["Shut down", 8], ["Do nothing", 0]]
        value: kcm.powerButton
        onPicked: value => kcm.powerButton = value
    }
    SettingsHeading { text: "Lock screen" }
    SettingsChoice { text: "Lock when unused for"; options: root.times; value: kcm.lockAfter; onPicked: value => kcm.lockAfter = value }
    Bigscreen.SwitchDelegate {
        text: "Ask for the password after sleep"
        checked: kcm.lockOnWake
        onToggled: kcm.lockOnWake = checked
    }
}
