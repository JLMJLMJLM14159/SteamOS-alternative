// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root

    property string label
    property string icon
    property bool chosen: false
    property bool arrow: false

    height: Style.px(38)
    Rectangle {
        anchors.fill: parent
        radius: Style.px(8)
        color: root.focused(0) || root.chosen ? Style.focusFill : "transparent"
        border.width: root.focused(0) ? 2 : 0
        border.color: Style.focus
        Accessible.role: Accessible.Button
        Accessible.name: root.label
        MouseArea {
            anchors.fill: parent
            hoverEnabled: true
            onPositionChanged: if (!root.activeFocus) root.forceActiveFocus()
            onClicked: root.press(0)
        }
    }
    Kirigami.Icon {
        id: picture
        x: Style.px(12)
        anchors.verticalCenter: parent.verticalCenter
        width: Style.px(24); height: width
        source: root.icon
        isMask: true
        color: Style.text
    }
    Label {
        anchors { left: picture.right; leftMargin: Style.px(14); right: mark.left; verticalCenter: parent.verticalCenter }
        text: root.label
    }
    Kirigami.Icon {
        id: mark
        anchors { right: parent.right; rightMargin: Style.px(12); verticalCenter: parent.verticalCenter }
        width: Style.px(18); height: width
        source: root.chosen ? "checkmark-symbolic" : "go-next-symbolic"
        isMask: true
        color: Style.soft
        visible: root.chosen || root.arrow
    }
}
