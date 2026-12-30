// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root
    property string text
    height: Style.px(46)
    onActivated: menu.page = "menu"
    Rectangle {
        anchors.fill: parent
        radius: Style.px(8)
        color: root.activeFocus ? Style.focusFill : "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Style.focus
        MouseArea { anchors.fill: parent; onClicked: root.press(0) }
    }
    Kirigami.Icon {
        id: arrow
        x: Style.px(8); anchors.verticalCenter: parent.verticalCenter
        width: Style.px(24); height: width; source: "go-previous-symbolic"; isMask: true; color: Style.text
    }
    Label { anchors { left: arrow.right; leftMargin: Style.px(10); verticalCenter: parent.verticalCenter } text: root.text; size: 24; font.bold: true }
}
