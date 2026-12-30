// SPDX-License-Identifier: GPL-2.0-or-later
// "Are you sure?" Cancel is always the one selected first.
import QtQuick

FocusScope {
    id: root

    property string title
    property string message
    property string action
    property var accept: null
    property var cameFrom: null
    property int cameFromCell: 0

    visible: false
    anchors.fill: parent

    function ask(row, newTitle, newMessage, newAction, callback) {
        cameFrom = row
        cameFromCell = row.cell
        title = newTitle
        message = newMessage
        action = newAction
        accept = callback
        buttons.cell = 0
        visible = true
        buttons.forceActiveFocus()
    }
    function finish(accepted) {
        if (!visible)
            return
        visible = false
        const callback = accept
        accept = null
        if (accepted && callback)
            callback()
        // Go back to where you were, so Cancel feels like nothing happened.
        if (cameFrom && cameFrom.visible) {
            cameFrom.forceActiveFocus()
            cameFrom.cell = cameFromCell
        }
        cameFrom = null
    }

    Keys.onEscapePressed: finish(false)
    Keys.onBackPressed: finish(false)
    Keys.onCancelPressed: finish(false)
    Keys.onUpPressed: {}
    Keys.onDownPressed: {}

    Rectangle {
        anchors.fill: parent
        color: "#aa000000"
        MouseArea { anchors.fill: parent; hoverEnabled: true; onClicked: root.finish(false) }
    }
    Rectangle {
        anchors.centerIn: parent
        width: Style.px(480)
        height: body.implicitHeight + Style.px(56)
        radius: Style.px(14)
        color: "#262c34"
        MouseArea { anchors.fill: parent }
        Column {
            id: body
            anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: Style.px(28) }
            spacing: Style.px(10)
            Label { width: parent.width; text: root.title; size: 25; font.bold: true }
            Label { width: parent.width; text: root.message; size: 17; color: Style.soft; wrapMode: Text.Wrap }
            Item { width: 1; height: Style.px(4) }
            MenuRow {
                id: buttons
                height: Style.px(42)
                cells: 2
                onActivated: cell => root.finish(cell === 1)
                Cell { row: buttons; index: 0; label: "Cancel"; width: (parent.width - Style.px(10)) / 2; height: parent.height; fill: Style.button }
                Cell { row: buttons; index: 1; label: root.action; x: (parent.width + Style.px(10)) / 2; width: (parent.width - Style.px(10)) / 2; height: parent.height
                       color: Style.danger; border.width: focused ? 3 : 0 }
            }
        }
    }
}
