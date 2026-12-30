// SPDX-License-Identifier: GPL-2.0-or-later
// One line of the menu. Left and right move between its cells, such as an app and its close button.
import QtQuick

FocusScope {
    id: root

    readonly property bool isMenuRow: visible && enabled
    property int cell: 0
    property int cells: 1
    signal activated(int cell)
    signal nudged(int direction) // left or right on a slider

    property bool slider: false
    width: parent ? parent.width : 0
    onActiveFocusChanged: if (!activeFocus) cell = 0

    function focused(index) { return activeFocus && cell === index }
    function press(index) {
        cell = index
        forceActiveFocus()
        activated(index)
    }

    Keys.onPressed: event => {
        switch (event.key) {
        case Qt.Key_Left:
            slider ? nudged(-1) : cell = Math.max(0, cell - 1)
            break
        case Qt.Key_Right:
            slider ? nudged(1) : cell = Math.min(cells - 1, cell + 1)
            break
        case Qt.Key_Return:
        case Qt.Key_Enter:
        case Qt.Key_Space:
            if (!event.isAutoRepeat)
                activated(cell)
            break
        default:
            return
        }
        event.accepted = true
    }
}
