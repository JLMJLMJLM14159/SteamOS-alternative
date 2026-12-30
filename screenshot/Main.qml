// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Window {
    id: root

    readonly property real unit: Math.max(0.6, Math.min(width / 1280, height / 800))
    readonly property var actions: [["Copy", () => shots.copy()], ["Save to disk", () => shots.save()], ["Cancel", () => shots.cancel()]]
    property int chosen: 0

    title: "Screenshot"
    width: 1280
    height: 800
    color: "#14171c"
    visible: shots.count > 0
    onClosing: shots.cancelAll()

    Connections {
        target: shots
        function onChanged() { root.chosen = 0 }
    }

    component Words: Text { color: "#eef2f6"; font.pixelSize: Math.round(16 * root.unit) }

    Item {
        anchors { fill: parent; margins: 28 * root.unit }
        focus: true
        Keys.onLeftPressed: root.chosen = Math.max(0, root.chosen - 1)
        Keys.onRightPressed: root.chosen = Math.min(2, root.chosen + 1)
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) root.actions[root.chosen][1]() }
        Keys.onEnterPressed: root.actions[root.chosen][1]()
        Keys.onSpacePressed: root.actions[root.chosen][1]()
        Keys.onEscapePressed: root.chosen = 2 // needs a second press, so Back can't lose a picture

        Words { id: title; text: "Screenshot"; font.pixelSize: Math.round(24 * root.unit); font.bold: true }
        Words {
            anchors { right: parent.right; verticalCenter: title.verticalCenter }
            color: shots.message ? "#ff9ca1" : "#aab4bf"
            text: shots.message || (shots.count > 1 ? "1 of " + shots.count + ", not saved yet" : "Not saved yet")
        }
        Image {
            anchors { top: title.bottom; bottom: buttons.top; left: parent.left; right: parent.right; margins: 20 * root.unit }
            source: shots.count > 0 ? "image://shot/" + shots.serial : ""
            fillMode: Image.PreserveAspectFit
            cache: false
            smooth: true
            mipmap: true
        }
        Row {
            id: buttons
            anchors { bottom: parent.bottom; horizontalCenter: parent.horizontalCenter }
            spacing: 14 * root.unit
            Repeater {
                model: root.actions.length
                delegate: Rectangle {
                    required property int index
                    readonly property bool focused: root.chosen === index
                    width: 200 * root.unit
                    height: 48 * root.unit
                    radius: 8 * root.unit
                    color: focused ? "#21465a" : "#39414b"
                    border.width: focused ? 2 : 0
                    border.color: "#3daee9"
                    Accessible.role: Accessible.Button
                    Accessible.name: root.actions[index][0]
                    Words { anchors.centerIn: parent; text: root.actions[index][0] }
                    MouseArea { anchors.fill: parent; hoverEnabled: true; onEntered: root.chosen = index; onClicked: root.actions[index][1]() }
                }
            }
        }
    }
}
