// SPDX-License-Identifier: GPL-2.0-or-later
// Notifications you haven't looked at yet.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

Page {
    id: root
    property date now: new Date()
    onBack: menu.page = "menu"
    onVisibleChanged: if (visible) now = new Date()

    function ago(time) {
        const minutes = Math.max(0, Math.floor((now - new Date(time)) / 60000))
        return minutes < 1 ? "now" : minutes < 60 ? minutes + " min" : minutes < 1440 ? Math.floor(minutes / 60) + " h" : Math.floor(minutes / 1440) + " d"
    }

    fixedTop: [
        PageTitle { text: "Notifications" },
        LinkRow {
            visible: notifications.missed.length > 0
            label: "Clear all"
            icon: "edit-clear-all-symbolic"
            onActivated: notifications.dismissAll()
        }
    ]
    Repeater {
        model: notifications.missed
        delegate: MenuRow {
            id: row
            required property var modelData
            height: Math.max(Style.px(64), words.implicitHeight + Style.px(20))
            cells: 2
            onActivated: cell => cell === 0 ? notifications.openMissed(modelData.id) : notifications.dismissMissed(modelData.id)
            Rectangle {
                anchors { fill: parent; topMargin: Style.px(3); bottomMargin: Style.px(3) }
                radius: Style.px(8)
                color: row.focused(0) ? Style.focusFill : Style.card
                border.width: row.focused(0) ? 2 : 0
                border.color: Style.focus
                Accessible.role: Accessible.Button
                Accessible.name: row.modelData.app + ", " + row.modelData.title
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onPositionChanged: if (!row.focused(0)) { row.cell = 0; row.forceActiveFocus() }
                    onClicked: row.press(0)
                }
            }
            Kirigami.Icon {
                id: picture
                x: Style.px(12); anchors.verticalCenter: parent.verticalCenter
                width: Style.px(28); height: width
                source: row.modelData.icon
                fallback: "preferences-desktop-notification"
            }
            Column {
                id: words
                anchors { left: picture.right; leftMargin: Style.px(12); right: clear.left; rightMargin: Style.px(8); verticalCenter: parent.verticalCenter }
                Label { width: parent.width; text: row.modelData.app + " · " + root.ago(row.modelData.time); size: 12; color: Style.soft }
                Label { width: parent.width; text: row.modelData.title; size: 16 }
                Label { width: parent.width; text: row.modelData.text; size: 14; color: "#cdd5dd"; wrapMode: Text.Wrap; maximumLineCount: 3; visible: text.length > 0 }
            }
            Cell {
                id: clear
                row: row; index: 1
                anchors { right: parent.right; rightMargin: Style.px(8); verticalCenter: parent.verticalCenter }
                width: Style.px(34); height: width
                icon: "window-close-symbolic"
                hint: "Clear"
                fill: Style.button
            }
        }
    }
    Label { visible: notifications.missed.length === 0; text: "Nothing new."; size: 15; color: Style.soft; leftPadding: Style.px(12) }
}
