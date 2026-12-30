// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Text {
    property real size: 18
    property real unit: 1
    color: Style.text
    font.pixelSize: Math.round(size * unit)
    elide: Text.ElideRight
    textFormat: Text.PlainText
}
