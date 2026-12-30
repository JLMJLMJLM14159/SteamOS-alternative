// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root

    property string name
    property var appIcon
    property bool attention
    property bool current

    height: Style.px(42)
    cells: 3
    z: activeFocus ? 1 : 0

    Rectangle {
        anchors.fill: parent
        anchors.topMargin: Style.px(1)
        anchors.bottomMargin: Style.px(1)
        radius: Style.px(8)
        color: root.attention ? Style.attention : root.focused(0) ? Style.focusFill : root.current ? Style.card : "transparent"
        border.width: root.focused(0) ? 2 : 0
        border.color: Style.focus
        Accessible.role: Accessible.Button
        Accessible.name: root.attention ? root.name + ", needs attention" : root.name
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onPositionChanged: if (!root.focused(0)) { root.cell = 0; root.forceActiveFocus() }
            onClicked: root.press(0)
        }
    }
    Kirigami.Icon {
        id: picture
        x: Style.px(12)
        anchors.verticalCenter: parent.verticalCenter
        width: Style.px(24)
        height: width
        source: root.appIcon
        fallback: "application-x-executable"
    }
    Column {
        anchors { left: picture.right; leftMargin: Style.px(14); right: closeButton.left; rightMargin: Style.px(8); verticalCenter: parent.verticalCenter }
        Label { width: parent.width; text: root.name; size: root.attention ? 16 : 18 }
        Label { width: parent.width; text: "Needs attention"; size: 12; visible: root.attention }
    }
    Cell {
        id: closeButton
        row: root; index: 1
        anchors { right: stopButton.left; rightMargin: Style.px(8); verticalCenter: parent.verticalCenter }
        width: Style.px(34); height: width
        icon: "window-close-symbolic"
        hint: "Close"
        fill: root.attention ? Style.attentionButton : root.current ? Style.button : Style.card
    }
    Cell {
        id: stopButton
        row: root; index: 2
        anchors { right: parent.right; rightMargin: Style.px(1); verticalCenter: parent.verticalCenter }
        width: Style.px(34); height: width
        icon: "qrc:/qt/qml/org/consolesession/menu/icons/force-quit.svg"
        hint: "Force quit"
        fill: root.attention ? Style.attentionButton : root.current ? Style.button : Style.card
    }
}
