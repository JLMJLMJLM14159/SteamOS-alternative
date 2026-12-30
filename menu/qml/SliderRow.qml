// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root

    property string label
    property var icon
    property bool maskIcon: true
    property bool arrow: false
    property int value: 0
    signal moved(int value)

    slider: true
    height: Style.px(label ? 48 : 36)
    onNudged: direction => moved(Math.max(0, Math.min(100, value + direction * 5)))

    Accessible.role: Accessible.Slider
    Accessible.name: label

    Rectangle {
        anchors.fill: parent
        radius: Style.px(8)
        color: root.activeFocus ? Style.focusFill : "transparent"
        border.width: root.activeFocus ? 2 : 0
        border.color: Style.focus
    }
    Label {
        visible: root.label.length > 0
        anchors { left: track.left; right: track.right; top: parent.top; topMargin: Style.px(4) }
        text: root.label
        size: 15
    }
    Kirigami.Icon {
        id: picture
        x: Style.px(12)
        anchors.verticalCenter: track.verticalCenter
        width: Style.px(22); height: width
        source: root.icon
        isMask: root.maskIcon
        color: Style.text
    }
    Rectangle {
        id: track
        anchors { left: picture.right; leftMargin: Style.px(14); right: number.left; rightMargin: Style.px(12) }
        y: root.label ? Style.px(32) : Math.round((root.height - height) / 2)
        height: Style.px(6)
        radius: height / 2
        color: "#3b434d"
        Rectangle { width: parent.width * root.value / 100; height: parent.height; radius: height / 2; color: Style.focus }
        Rectangle {
            x: parent.width * root.value / 100 - width / 2
            anchors.verticalCenter: parent.verticalCenter
            width: Style.px(18); height: width; radius: width / 2
            color: Style.text
        }
        MouseArea {
            anchors { fill: parent; margins: -Style.px(12) }
            preventStealing: true
            function send(mouse) {
                root.forceActiveFocus()
                root.moved(Math.round(Math.max(0, Math.min(1, (mouse.x - Style.px(12)) / track.width)) * 100))
            }
            onPressed: mouse => send(mouse)
            onPositionChanged: mouse => send(mouse)
        }
    }
    Label {
        id: number
        anchors { right: parent.right; rightMargin: Style.px(root.arrow ? 34 : 12); verticalCenter: track.verticalCenter }
        width: Style.px(28)
        horizontalAlignment: Text.AlignRight
        text: root.value
        size: 14
        color: Style.soft
    }
    Kirigami.Icon {
        visible: root.arrow
        anchors { right: parent.right; rightMargin: Style.px(6); verticalCenter: track.verticalCenter }
        width: Style.px(18); height: width
        source: "go-next-symbolic"
        isMask: true
        color: Style.soft
        MouseArea { anchors.fill: parent; anchors.margins: -Style.px(8); onClicked: root.press(0) }
    }
}
