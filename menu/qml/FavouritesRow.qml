// SPDX-License-Identifier: GPL-2.0-or-later
// Your favourites, as one row of icons. Only the first few fit; the home screen has them all.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root
    readonly property var shown: catalog.favourites.slice(0, 7)
    visible: shown.length > 0
    z: 1 // keeps the name label above the next row
    height: Style.px(56)
    cells: shown.length
    onActivated: cell => menu.startApp(shown[cell].key)
    Keys.onMenuPressed: menu.Options(shown[cell].key)

    Row {
        anchors.verticalCenter: parent.verticalCenter
        spacing: Math.floor((root.width - 7 * Style.px(46)) / 6)
        Repeater {
            model: shown
            delegate: Rectangle {
                id: pin
                required property int index
                required property var modelData
                readonly property bool focused: root.focused(index)
                width: Style.px(46); height: width
                radius: Style.px(10)
                color: focused ? Style.focusFill : Style.card
                border.width: focused ? 2 : 0
                border.color: Style.focus
                Accessible.role: Accessible.Button
                Accessible.name: modelData.name
                Kirigami.Icon { anchors.centerIn: parent; width: Style.px(34); height: width; source: pin.modelData.icon; fallback: "application-x-executable" }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onPositionChanged: if (!pin.focused) { root.cell = pin.index; root.forceActiveFocus() }
                    acceptedButtons: Qt.LeftButton | Qt.RightButton
                    onClicked: mouse => mouse.button === Qt.RightButton ? menu.Options(pin.modelData.key) : root.press(pin.index)
                    onPressAndHold: menu.Options(pin.modelData.key)
                }
            }
        }
    }
    // The name of the selected one.
    Rectangle {
        visible: root.activeFocus && root.cell < root.cells
        z: 10
        anchors { top: parent.bottom; topMargin: -Style.px(4) }
        x: Math.max(0, Math.min(root.width - width, root.cell * (root.width - Style.px(46)) / 6 + Style.px(23) - width / 2))
        width: name.implicitWidth + Style.px(14)
        height: name.implicitHeight + Style.px(6)
        radius: Style.px(5)
        color: "#000000"
        Label { id: name; anchors.centerIn: parent; text: root.cell < root.cells ? shown[root.cell].name : ""; size: 13 }
    }
}
