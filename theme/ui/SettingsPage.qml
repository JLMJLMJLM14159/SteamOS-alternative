// SPDX-License-Identifier: GPL-2.0-or-later
// A page in Bigscreen's Settings. Up and down move between its rows, so pages only list them.
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.kde.bigscreen as Bigscreen

Bigscreen.ScrollablePage {
    id: root

    default property alias rows: column.data
    property Item lastRow: null

    background: null
    leftPadding: Kirigami.Units.smallSpacing
    rightPadding: Kirigami.Units.smallSpacing
    topPadding: Kirigami.Units.smallSpacing
    bottomPadding: Kirigami.Units.smallSpacing

    function choices() {
        return Array.from(column.children).filter(item => item.visible && item.enabled && "clicked" in item && item.focusPolicy !== Qt.NoFocus)
    }
    function move(step) {
        const all = choices()
        const next = all[all.findIndex(item => item.activeFocus) + step]
        if (next)
            next.forceActiveFocus(Qt.TabFocusReason)
        return !!next
    }

    Window.onActiveFocusItemChanged: {
        const row = choices().find(item => item.activeFocus)
        if (row)
            lastRow = row
    }
    // If the selected row goes away, select the first one instead of nothing.
    Connections {
        target: root.lastRow
        function onVisibleChanged() {
            if (root.lastRow && !root.lastRow.visible && root.visible) {
                root.lastRow = null
                Qt.callLater(() => { const all = root.choices(); if (all.length) all[0].forceActiveFocus() })
            }
        }
    }
    onActiveFocusChanged: {
        if (!activeFocus)
            return
        const all = choices()
        if (all.length)
            (all.includes(lastRow) ? lastRow : all[0]).forceActiveFocus()
    }

    ColumnLayout {
        id: column
        spacing: 0
        KeyNavigation.left: root.KeyNavigation.left
        Keys.onUpPressed: event => { event.accepted = root.move(-1) }
        Keys.onDownPressed: event => { event.accepted = root.move(1) }
    }
}
