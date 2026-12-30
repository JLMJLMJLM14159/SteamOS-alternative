// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    title: "More Settings"

    SettingsNote { text: "These open KDE's own pages, which are easier with a mouse or touch." }
    Repeater {
        model: kcm.links
        delegate: Bigscreen.ButtonDelegate {
            required property var modelData
            icon.name: modelData.icon
            text: modelData.name
            description: modelData.about
            onClicked: kcm.open(modelData.id)
        }
    }
}
