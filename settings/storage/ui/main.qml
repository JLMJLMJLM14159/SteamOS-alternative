// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.bigscreen as Bigscreen
import org.consolesession.ui

SettingsPage {
    id: root
    title: "Storage"

    Repeater {
        model: kcm.drives
        delegate: Bigscreen.ButtonDelegate {
            id: drive
            required property var modelData
            icon.name: "drive-harddisk-symbolic"
            text: modelData.name
            description: modelData.text + (modelData.used > 0.9 ? ". Nearly full" : "")
            trailing: Item {
                implicitWidth: Kirigami.Units.gridUnit * 14
                implicitHeight: 8
                Rectangle { width: parent.implicitWidth; height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: Style.button; border.color: "#566270" }
                Rectangle { width: Math.max(8, parent.implicitWidth * drive.modelData.used); height: 8; radius: 4; anchors.verticalCenter: parent.verticalCenter; color: drive.modelData.used > 0.9 ? "#d0525b" : Style.focus }
            }
            onClicked: Qt.openUrlExternally("file://" + encodeURI(modelData.path))
        }
    }
    Bigscreen.ButtonDelegate { text: "Check again"; icon.name: "view-refresh-symbolic"; onClicked: kcm.refresh() }
    SettingsNote { text: "Select a drive to see its files. Uninstall games in the app you installed them with." }
}
