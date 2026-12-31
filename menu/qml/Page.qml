// SPDX-License-Identifier: GPL-2.0-or-later
// Rows in a column. Up and down move between them. The middle scrolls; rows in fixedTop and fixedBottom always stay in view.
import QtQuick

Item {
    id: root

    default property alias content: column.data
    property alias fixedTop: topColumn.data
    property alias fixedBottom: bottomColumn.data
    signal back()
    property bool locked: false // while a question is open, it has the focus
    property int lastRow: 0
    implicitHeight: topColumn.height + column.implicitHeight + bottomColumn.height

    // Rows come and go as apps open and close. If the selected one goes, select its neighbour.
    function keepFocus() {
        if (!menu.visible || !visible || locked)
            return
        const all = allRows()
        if (all.length && !all.some(row => row.activeFocus))
            all[Math.max(0, Math.min(lastRow, all.length - 1))].forceActiveFocus()
    }
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            const now = root.visible ? root.allRows().findIndex(row => row.activeFocus) : -1
            if (now >= 0)
                root.lastRow = now
        }
    }

    function allRows() { return rows(topColumn, topColumn).concat(rows(column, column), rows(bottomColumn, bottomColumn)) }
    function rows(item, within) {
        within.forceLayout()
        let found = []
        for (const child of item.children) {
            if (child.isMenuRow)
                found.push(child)
            else if (child.visible && child.isMenuRow === undefined)
                found = found.concat(rows(child, within))
        }
        return found.sort((a, b) => a.mapToItem(within, 0, 0).y - b.mapToItem(within, 0, 0).y)
    }
    function show(row) {
        if (!rows(column, column).includes(row))
            return
        const y = row.mapToItem(column, 0, 0).y
        const edge = Style.px(28)
        if (y - edge < scroll.contentY)
            scroll.contentY = Math.max(0, y - edge)
        else if (y + row.height + edge > scroll.contentY + scroll.height)
            scroll.contentY = Math.max(0, Math.min(scroll.contentHeight - scroll.height, y + row.height + edge - scroll.height))
    }
    function toTop() { scroll.contentY = 0 }
    function focusFirst() {
        toTop()
        lastRow = 0
        const all = allRows()
        if (all.length)
            all[0].forceActiveFocus()
    }
    function move(step) {
        const all = allRows()
        if (!all.length)
            return
        const now = all.findIndex(row => row.activeFocus)
        const next = all[now < 0 ? 0 : Math.max(0, Math.min(all.length - 1, now + step))]
        next.forceActiveFocus()
        show(next)
    }

    Keys.onUpPressed: move(-1)
    Keys.onDownPressed: move(1)
    Keys.onEscapePressed: back()
    Keys.onBackPressed: back()
    Keys.onCancelPressed: back()

    Column { id: topColumn; width: root.width }
    Flickable {
        id: scroll
        anchors { top: topColumn.bottom; bottom: bottomColumn.top; left: parent.left; right: parent.right }
        contentHeight: column.implicitHeight
        clip: true
        boundsBehavior: Flickable.StopAtBounds
        Column {
            id: column
            width: root.width
            onChildrenChanged: Qt.callLater(root.keepFocus)
            onImplicitHeightChanged: Qt.callLater(root.keepFocus)
        }
    }
    // A fade says there is more below.
    Rectangle {
        anchors { bottom: scroll.bottom; left: parent.left; right: parent.right }
        height: Style.px(26)
        visible: scroll.contentHeight - scroll.contentY - scroll.height > 1
        gradient: Gradient {
            GradientStop { position: 0; color: "#001b1f25" }
            GradientStop { position: 1; color: Style.solid }
        }
    }
    Column { id: bottomColumn; width: root.width; anchors.bottom: parent.bottom }
}
