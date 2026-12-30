// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    title: "Side Menu"

    Bigscreen.SwitchDelegate {
        text: "Controller helper"
        description: "Keeps the controller working on the home screen while Steam is open. Changing this restarts the side menu"
        checked: kcm.controllerHelper
        onToggled: kcm.controllerHelper = checked
    }
    Bigscreen.ButtonDelegate { text: "Look for new apps and games"; description: "Updates the Apps page now"; icon.name: "view-refresh-symbolic"; onClicked: kcm.findGames() }
    SettingsChoice {
        text: "On-screen keyboard"
        options: [["Automatic", "auto"], ["Always", "always"], ["Never", "never"]]
        value: kcm.keyboard
        onPicked: value => kcm.keyboard = value
    }
    SettingsNote { text: "Automatic shows it only when no real keyboard is connected. You can always open it with Keyboard in the side menu." }
    SettingsHeading { text: "If something goes wrong" }
    Bigscreen.ButtonDelegate { text: "Restart the side menu"; description: "Your apps stay open"; icon.name: "system-reboot-symbolic"; onClicked: kcm.restart() }
    Bigscreen.ButtonDelegate { text: "Save a log"; description: "A file you can send when asking for help"; icon.name: "document-save-symbolic"; onClicked: kcm.saveLog() }
    SettingsNote { visible: text.length > 0; text: kcm.status }
}
