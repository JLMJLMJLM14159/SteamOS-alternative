// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Text {
    property int size: 18
    color: Style.text
    font.pixelSize: Style.px(size)
    elide: Text.ElideRight
    textFormat: Text.PlainText // app names and messages are never treated as markup
    verticalAlignment: Text.AlignVCenter
}
