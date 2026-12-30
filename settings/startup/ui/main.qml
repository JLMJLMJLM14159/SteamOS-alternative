// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    id: root
    title: "Startup Apps"

    SettingsChoice {
        icon.name: "list-add-symbolic"
        text: "Add an app"
        options: kcm.others.map(app => [app.name, app.file])
        displayText: "Opens it every time you log in"
        onPicked: value => kcm.add(value)
    }
    SettingsHeading { text: "Open when you log in" }
    SettingsNote { visible: list.count === 0; text: "Nothing yet" }
    Repeater {
        id: list
        model: kcm.apps
        delegate: Bigscreen.SwitchDelegate {
            required property var modelData
            icon.name: modelData.icon
            text: modelData.name
            checked: modelData.on
            onToggled: { const file = modelData.file, on = checked; Qt.callLater(() => kcm.setOn(file, on)) }
        }
    }
}
