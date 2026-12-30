// SPDX-License-Identifier: GPL-2.0-or-later
// The scroll wheel on the home screen. Scrolling moves between rows, and shift-scrolling (or scrolling sideways) moves
// along the selected row, just like the arrow keys. Clicks go through to what's underneath.
import QtQuick
import org.kde.bigscreen as Bigscreen

MouseArea {
    id: root

    required property Item rows

    property real turnedX: 0
    property real turnedY: 0

    acceptedButtons: Qt.NoButton
    z: 1

    onWheel: wheel => {
        wheel.accepted = true;
        const sideways = (wheel.modifiers & Qt.ShiftModifier) !== 0;
        const x = wheel.angleDelta.x + (sideways ? wheel.angleDelta.y : 0);
        const y = sideways ? 0 : wheel.angleDelta.y;
        forget.restart();
        // One notch of a mouse wheel is 120. Touchpads send many small amounts, often in both directions at once.
        if (Math.abs(x) > Math.abs(y)) {
            turnedY = 0;
            turnedX = turnedX * x < 0 ? x : turnedX + x;
        } else {
            turnedX = 0;
            turnedY = turnedY * y < 0 ? y : turnedY + y;
        }
        for (; Math.abs(turnedX) >= 120; turnedX -= 120 * Math.sign(turnedX))
            step(turnedX < 0 ? 1 : -1, 0);
        for (; Math.abs(turnedY) >= 120; turnedY -= 120 * Math.sign(turnedY))
            step(0, turnedY < 0 ? 1 : -1);
    }

    Timer {
        id: forget
        interval: 400
        onTriggered: root.turnedX = root.turnedY = 0
    }

    function isRow(item) {
        return !!item && item.navigationDown !== undefined && item.currentIndex !== undefined;
    }

    function step(right, down) {
        let item = root.Window.activeFocusItem;
        // A favourite being moved is only for the arrow keys.
        for (let i = item; i; i = i.parent) {
            if (i.moving === true && i.modelData !== undefined)
                return;
        }
        while (item && item !== rows && !isRow(item) && !(item instanceof GridView))
            item = item.parent;

        if (item instanceof GridView) {
            const before = item.currentIndex;
            const column = before % Math.max(1, Math.floor(item.width / item.cellWidth + 0.01));
            if (down > 0)
                item.moveCurrentIndexDown();
            else if (down < 0)
                item.moveCurrentIndexUp();
            else if (right > 0 && column < Math.floor(item.width / item.cellWidth + 0.01) - 1)
                item.moveCurrentIndexRight();
            else if (right < 0 && column > 0)
                item.moveCurrentIndexLeft();
            return;
        }
        if (!isRow(item)) {
            // The buttons at the top are selected.
            if (down > 0)
                rows.forceActiveFocus();
            return;
        }
        if (down) {
            const next = down > 0 ? item.navigationDown : item.navigationUp;
            if (!isRow(next))
                return;
            next.forceActiveFocus();
        } else {
            const next = item.currentIndex + right;
            if (next < 0 || next >= item.count)
                return;
            item.currentIndex = next;
        }
        Bigscreen.NavigationSoundEffects.playMovingSound();
    }
}
