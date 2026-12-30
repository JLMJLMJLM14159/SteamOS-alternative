// SPDX-License-Identifier: GPL-2.0-or-later
// Free storage, and whether an update is waiting for a restart.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root
    enabled: system.updateReady // nothing to select otherwise
    height: Style.px(30)
    onActivated: menu.openSettings("kcm_console_about")

    Rectangle {
        anchors { fill: parent; margins: Style.px(1) }
        radius: Style.px(6)
        color: root.activeFocus ? Style.focusFill : "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Style.focus
    }
    Label {
        anchors { left: parent.left; leftMargin: Style.px(4); verticalCenter: parent.verticalCenter }
        text: system.freeSpace.length ? system.freeSpace + " free" : ""
        size: 14
        color: system.spaceLow ? "#ff8087" : Style.soft
    }
    Row {
        visible: system.updateReady
        anchors { right: parent.right; rightMargin: Style.px(6); verticalCenter: parent.verticalCenter }
        spacing: Style.px(5)
        Kirigami.Icon { width: Style.px(16); height: width; anchors.verticalCenter: parent.verticalCenter; source: "system-software-update-symbolic"; isMask: true; color: "#7cc4f0" }
        Label { text: "Update ready"; size: 14; color: "#7cc4f0" }
    }
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: if (!root.activeFocus) root.forceActiveFocus()
        onClicked: root.press(0)
    }
    Accessible.role: Accessible.Button
    Accessible.name: "Update ready"
}
