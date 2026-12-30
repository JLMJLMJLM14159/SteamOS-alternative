// SPDX-License-Identifier: GPL-2.0-or-later
// A button inside a MenuRow.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

Rectangle {
    id: root

    required property var row
    required property int index
    property string label
    property string icon
    property string hint
    property color fill: Style.card
    readonly property bool focused: row.focused(index)

    radius: Style.px(8)
    color: focused ? Style.focusFill : fill
    border.width: focused ? 2 : 0
    border.color: Style.focus

    Accessible.role: Accessible.Button
    Accessible.name: label || hint

    Label {
        anchors.fill: parent
        anchors.margins: Style.px(4)
        horizontalAlignment: Text.AlignHCenter
        text: root.label
        size: 16
        visible: text.length > 0
    }
    Kirigami.Icon {
        anchors.centerIn: parent
        width: Style.px(20)
        height: width
        source: root.icon
        isMask: true
        color: Style.text
        visible: root.icon.length > 0
    }
    // Says what an icon-only button does while it is selected.
    Rectangle {
        visible: root.focused && root.hint.length > 0
        z: 10
        anchors { right: parent.right; bottom: parent.top; bottomMargin: Style.px(3) }
        width: tip.implicitWidth + Style.px(14)
        height: tip.implicitHeight + Style.px(6)
        radius: Style.px(5)
        color: "#000000"
        Label { id: tip; anchors.centerIn: parent; text: root.hint; size: 13 }
    }
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: if (!root.focused) { root.row.cell = root.index; root.row.forceActiveFocus() }
        onClicked: root.row.press(root.index)
    }
}
