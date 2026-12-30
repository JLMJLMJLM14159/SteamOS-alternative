// SPDX-License-Identifier: GPL-2.0-or-later
// A scrolling column of rows. Up and down move between them.
import QtQuick

Flickable {
    id: root

    default property alias content: column.data
    signal back()
    property bool locked: false // while a question is open, it has the focus
    property int lastRow: 0

    contentHeight: column.implicitHeight
    clip: true
    boundsBehavior: Flickable.StopAtBounds

    // Rows come and go as apps open and close. If the selected one goes, select its neighbour.
    function keepFocus() {
        if (!menu.visible || !visible || locked)
            return
        const all = rows(column)
        if (all.length && !all.some(row => row.activeFocus))
            all[Math.max(0, Math.min(lastRow, all.length - 1))].forceActiveFocus()
    }
    Connections {
        target: root.Window.window
        function onActiveFocusItemChanged() {
            const now = root.visible ? root.rows(column).findIndex(row => row.activeFocus) : -1
            if (now >= 0)
                root.lastRow = now
        }
    }

    function rows(item) {
        column.forceLayout()
        let found = []
        for (const child of item.children) {
            if (child.isMenuRow)
                found.push(child)
            else if (child.visible && child.isMenuRow === undefined)
                found = found.concat(rows(child))
        }
        return found.sort((a, b) => a.mapToItem(column, 0, 0).y - b.mapToItem(column, 0, 0).y)
    }
    function show(row) {
        const top = row.mapToItem(column, 0, 0).y
        const edge = Style.px(28)
        if (top - edge < contentY)
            contentY = Math.max(0, top - edge)
        else if (top + row.height + edge > contentY + height)
            contentY = Math.max(0, Math.min(contentHeight - height, top + row.height + edge - height))
    }
    function focusFirst() {
        contentY = 0
        lastRow = 0
        const all = rows(column)
        if (all.length)
            all[0].forceActiveFocus()
    }
    function move(step) {
        const all = rows(column)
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

    Column {
        id: column
        width: root.width
        onChildrenChanged: Qt.callLater(root.keepFocus)
        onImplicitHeightChanged: Qt.callLater(root.keepFocus)
    }
}
