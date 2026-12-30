// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami.primitives as Kirigami

Pressable {
    id: root
    property string icon
    property string value
    height: 38 * unit

    Kirigami.Icon {
        id: picture
        x: 12 * root.unit
        anchors.verticalCenter: parent.verticalCenter
        width: 24 * root.unit; height: width
        source: root.icon
        isMask: true
        color: Style.text
    }
    Words {
        id: name
        anchors { left: picture.right; leftMargin: 14 * root.unit; verticalCenter: parent.verticalCenter }
        unit: root.unit
        text: root.label
    }
    Words {
        anchors { left: name.right; leftMargin: 14 * root.unit; right: parent.right; rightMargin: 12 * root.unit; verticalCenter: parent.verticalCenter }
        horizontalAlignment: Text.AlignRight
        unit: root.unit
        size: 15
        color: Style.soft
        text: root.value
    }
}
