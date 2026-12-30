// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    id: root
    title: "Updates & About"
    property bool sure: false // "go back" needs a second press

    Bigscreen.ButtonDelegate {
        enabled: kcm.available
        icon.name: "system-software-update-symbolic"
        text: kcm.busy ? "Working…" : "Update now"
        description: "The system and your apps. This also happens by itself"
        onClicked: kcm.update()
    }
    Bigscreen.ButtonDelegate {
        visible: kcm.restartNeeded
        icon.name: "system-reboot-symbolic"
        text: "Restart to finish"
        description: "Asks first"
        onClicked: kcm.restart()
    }
    Bigscreen.ButtonDelegate {
        id: back
        visible: kcm.previous.length > 0
        icon.name: "edit-undo-symbolic"
        text: root.sure ? "Press again to go back" : "Go back to the previous version"
        description: (root.sure ? "Your files and apps stay. It takes effect after a restart: " : "If an update broke something: ") + kcm.previous
        onActiveFocusChanged: if (!activeFocus) root.sure = false
        onClicked: {
            if (root.sure)
                kcm.goBack()
            root.sure = !root.sure
        }
    }
    SettingsNote { visible: text.length > 0; text: kcm.status || (kcm.available ? "" : "Updates only work on an installed Vivid system.") }
    SettingsHeading { text: "This computer" }
    Repeater {
        model: kcm.facts
        delegate: Bigscreen.TextDelegate {
            required property var modelData
            text: modelData.name
            description: modelData.value
        }
    }
}
