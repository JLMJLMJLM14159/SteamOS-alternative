// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    title: "Night Light"

    Bigscreen.SwitchDelegate {
        text: "Night light"
        description: "Makes the screen warmer, which is easier on your eyes at night"
        checked: kcm.on
        onToggled: kcm.on = checked
    }
    SettingsChoice {
        enabled: kcm.on
        text: "When"
        options: [["At night", false], ["All the time", true]]
        value: kcm.always
        onPicked: value => kcm.always = value
    }
    SettingsChoice {
        enabled: kcm.on
        text: "How warm"
        options: [["A little", 5500], ["Medium", 4500], ["Warm", 3500], ["Very warm", 2500]]
        value: kcm.warmth
        onPicked: value => kcm.warmth = value
    }
    SettingsNote { text: "To choose the times for \"At night\", open More Settings, then Day and night times." }
}
