// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    id: root
    title: "Updates & About"
    property bool sure: false // "go back" needs a second press
    property bool details: false

    Bigscreen.ButtonDelegate {
        enabled: kcm.available
        icon.name: "system-software-update-symbolic"
        text: kcm.updating ? "Updating…" : kcm.busy ? "Working…" : kcm.problem.length > 0 ? "Try again" : "Update now"
        description: kcm.updating ? "You can close this and keep using the computer" : "The system and your apps. This also happens by itself"
        onClicked: kcm.update()
    }
    UpdateProgress { visible: kcm.updating || kcm.problem.length > 0 || kcm.news.length > 0 || kcm.status.length > 0 }
    Bigscreen.ButtonDelegate {
        visible: kcm.restartNeeded
        icon.name: "system-reboot-symbolic"
        text: "Restart to finish"
        description: "Asks first"
        onClicked: kcm.restart()
    }
    Bigscreen.ButtonDelegate {
        visible: kcm.log.length > 0
        icon.name: "view-list-text-symbolic"
        text: root.details ? "Hide details" : "Show details"
        description: "Everything the updater says"
        onClicked: root.details = !root.details
    }
    SettingsNote { visible: root.details && kcm.log.length > 0; text: kcm.log.join("\n"); font.family: "monospace"; wrapMode: Text.WrapAnywhere }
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
    SettingsNote { visible: !kcm.available; text: "Updates only work on an installed Vivid system." }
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
