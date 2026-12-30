// SPDX-License-Identifier: GPL-2.0-or-later
// Something you can select and press. Arrow keys move between them.
import QtQuick

FocusScope {
    id: root

    property string label
    property color fill: "transparent"
    property real unit: 1
    signal pressed()

    activeFocusOnTab: visible && enabled
    Accessible.role: Accessible.Button
    Accessible.name: label
    Accessible.onPressAction: pressed()

    function step(forward) {
        const next = nextItemInFocusChain(forward)
        if (next)
            next.forceActiveFocus(forward ? Qt.TabFocusReason : Qt.BacktabFocusReason)
    }
    Keys.onUpPressed: step(false)
    Keys.onDownPressed: step(true)
    Keys.onReturnPressed: event => { if (!event.isAutoRepeat) pressed() }
    Keys.onEnterPressed: event => { if (!event.isAutoRepeat) pressed() }
    Keys.onSpacePressed: event => { if (!event.isAutoRepeat) pressed() }

    Rectangle {
        anchors.fill: parent
        radius: 8 * root.unit
        color: root.activeFocus ? Style.focusFill : root.fill
        border.width: root.activeFocus ? 2 : 0
        border.color: Style.focus
    }
    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: if (!root.activeFocus) root.forceActiveFocus()
        onClicked: { root.forceActiveFocus(); root.pressed() }
    }
}
