// SPDX-License-Identifier: GPL-2.0-or-later
// Quick switches. Ones this computer doesn't have are left out.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

MenuRow {
    id: root

    readonly property var switches: {
        const list = []
        if (system.wifi >= 0)
            list.push({ name: "Wi-Fi", icon: "network-wireless-symbolic", on: system.wifi === 1, act: () => system.toggleWifi() })
        if (system.bluetooth >= 0)
            list.push({ name: "Bluetooth", icon: "network-bluetooth-symbolic", on: system.bluetooth === 1, act: () => system.toggleBluetooth() })
        list.push({ name: system.nightLightWaits ? "On at night" : "Night light", icon: "redshift-status-on-symbolic", on: system.nightLight, act: () => system.toggleNightLight() })
        list.push({ name: "Do not disturb", icon: "notifications-disabled-symbolic", on: notifications.quiet, act: () => notifications.quiet = !notifications.quiet })
        if (apps.current.key !== undefined)
            list.push({ name: "Keyboard", icon: "input-keyboard-virtual-symbolic", on: false, act: () => menu.openKeyboard() })
        return list
    }
    height: Style.px(66)
    cells: switches.length
    onActivated: cell => switches[cell].act()

    Row {
        anchors.fill: parent
        Repeater {
            model: root.cells // so switching one doesn't rebuild the row
            delegate: Item {
                id: button
                required property int index
                readonly property var info: root.switches[index] ?? ({ name: "", icon: "", on: false })
                readonly property bool focused: root.focused(index)
                width: root.width / root.cells
                height: root.height
                Accessible.role: Accessible.CheckBox
                Accessible.name: info.name
                Accessible.checked: info.on
                Rectangle {
                    id: circle
                    anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: Style.px(2) }
                    width: Style.px(42); height: width; radius: width / 2
                    color: button.info.on ? "#2a86b8" : button.focused ? Style.focusFill : Style.card
                    border.width: button.focused ? 3 : 0
                    border.color: button.info.on ? Style.text : Style.focus
                    Kirigami.Icon { anchors.centerIn: parent; width: Style.px(22); height: width; source: button.info.icon; isMask: true; color: Style.text }
                }
                Label {
                    anchors { top: circle.bottom; topMargin: Style.px(3); left: parent.left; right: parent.right }
                    horizontalAlignment: Text.AlignHCenter
                    text: button.info.name
                    size: 12
                    fontSizeMode: Text.HorizontalFit
                    minimumPixelSize: 8
                    color: button.focused ? Style.text : Style.soft
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onPositionChanged: if (!button.focused) { root.cell = button.index; root.forceActiveFocus() }
                    onClicked: root.press(button.index)
                }
            }
        }
    }
}
