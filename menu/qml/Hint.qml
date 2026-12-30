// SPDX-License-Identifier: GPL-2.0-or-later
// A controller button and what it does.
import QtQuick

Row {
    id: root
    property string button
    property string text
    spacing: Style.px(7)
    Rectangle {
        width: Style.px(root.button.length > 1 ? 32 : 22); height: Style.px(22); radius: height / 2; color: "#e6ebf0"
        Label { anchors.centerIn: parent; text: root.button; size: 12; font.bold: true; color: Style.footer }
    }
    Label { text: root.text; size: 14; height: Style.px(22); visible: text.length > 0 }
}
