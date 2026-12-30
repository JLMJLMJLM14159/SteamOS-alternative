// SPDX-License-Identifier: GPL-2.0-or-later
// Shown between logging in and the home screen.
import QtQuick
import org.consolesession.ui

Rectangle {
    id: root

    property int stage // KDE counts this up as things load
    readonly property real unit: Style.unitFor(width, height)

    color: Style.solid

    Column {
        anchors.centerIn: parent
        spacing: 22 * root.unit
        opacity: root.stage >= 5 ? 0 : 1
        Behavior on opacity { NumberAnimation { duration: 300 } }
        Words { anchors.horizontalCenter: parent.horizontalCenter; unit: root.unit; size: 22; text: "Starting" }
        Rectangle {
            width: 240 * root.unit
            height: 6 * root.unit
            radius: height / 2
            color: Style.button
            Rectangle {
                width: Math.max(parent.height, parent.width * Math.min(1, root.stage / 6))
                height: parent.height
                radius: height / 2
                color: Style.focus
                Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }
        }
    }
}
