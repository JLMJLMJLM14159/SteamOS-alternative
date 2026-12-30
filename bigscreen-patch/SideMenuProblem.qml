// SPDX-License-Identifier: GPL-2.0-or-later
// Asks our side menu to react to Home. If it can't, has a log saved and says where it is.
import QtQuick
import org.kde.layershell as LayerShell
import org.kde.plasma.workspace.dbus as DBus

Window {
    id: root

    property bool running: false
    property bool frozen: false
    property bool restarting: false
    property int chosen: 0
    readonly property real unit: Math.max(0.6, height / 800)
    readonly property var actions: [["Restart the menu", restart], ["Home screen", () => { close(); homeRequested() }], ["Close", () => close()]]
    signal homeRequested()

    function call(service, path, iface, member, args, done) {
        const message = { "service": service, "path": path, "iface": iface, "member": member, "arguments": args }
        DBus.SessionBus.asyncCall(message, done, done)
    }
    function systemd(member, args, done) {
        call("org.freedesktop.systemd1", "/org/freedesktop/systemd1", "org.freedesktop.systemd1.Manager", member, args, done)
    }

    function pressHome() {
        if (visible) {
            close()
        } else if (running) {
            answerTimer.restart()
            call("org.consolesession.Menu", "/Menu", "org.consolesession.Menu", "Home", [], () => {
                answerTimer.stop()
                if (root.frozen) // it was only slow
                    root.close()
            })
        } else {
            showProblem(false)
        }
    }
    function showProblem(isFrozen) {
        frozen = isFrozen
        restarting = false
        chosen = 0
        systemd("StartUnit", ["console-log.service", "replace"], () => {})
        showFullScreen()
    }
    function restart() {
        restarting = true
        restartTimer.restart()
        // It may have failed too often to be started again without this.
        systemd("ResetFailedUnit", ["console-menu.service"], () => systemd("RestartUnit", ["console-menu.service", "replace"], () => {}))
    }

    onRunningChanged: if (running && visible && restarting) close()
    onVisibleChanged: if (!visible) frozen = false

    Timer { id: answerTimer; interval: 3000; onTriggered: root.showProblem(true) }
    Timer { id: restartTimer; interval: 15000; onTriggered: root.restarting = false }

    LayerShell.Window.scope: "side-menu-problem"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityExclusive
    LayerShell.Window.exclusionZone: -1
    flags: Qt.FramelessWindowHint
    color: "#aa000000"

    component Words: Text {
        width: parent.width
        color: "#eef2f6"
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
        font.pixelSize: Math.round(17 * root.unit)
    }

    Rectangle {
        anchors.centerIn: parent
        width: 620 * root.unit
        height: body.implicitHeight + 56 * root.unit
        radius: 14 * root.unit
        color: "#262c34"
        focus: true

        Keys.onLeftPressed: root.chosen = Math.max(0, root.chosen - 1)
        Keys.onRightPressed: root.chosen = Math.min(2, root.chosen + 1)
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat) root.actions[root.chosen][1]() }
        Keys.onEnterPressed: root.actions[root.chosen][1]()
        Keys.onSpacePressed: root.actions[root.chosen][1]()
        Keys.onEscapePressed: root.close()
        Keys.onBackPressed: root.close()
        Keys.onCancelPressed: root.close()

        Column {
            id: body
            anchors { left: parent.left; right: parent.right; verticalCenter: parent.verticalCenter; margins: 28 * root.unit }
            spacing: 14 * root.unit
            Words {
                text: root.restarting ? "Restarting the side menu…" : root.frozen ? "The side menu isn't responding" : "The side menu isn't running"
                font.pixelSize: Math.round(25 * root.unit)
                font.bold: true
            }
            Words { color: "#aab4bf"; text: "A log of what went wrong is in your home folder, in “Side menu logs”. The newest file is the one to send." }
            Row {
                spacing: 10 * root.unit
                Repeater {
                    model: 3
                    delegate: Rectangle {
                        required property int index
                        readonly property bool focused: root.chosen === index
                        width: (body.width - 20 * root.unit) / 3
                        height: 44 * root.unit
                        radius: 8 * root.unit
                        color: focused ? "#21465a" : "#39414b"
                        border.width: focused ? 2 : 0
                        border.color: "#3daee9"
                        Accessible.role: Accessible.Button
                        Accessible.name: root.actions[index][0]
                        Words { anchors.centerIn: parent; horizontalAlignment: Text.AlignHCenter; text: root.actions[parent.index][0]; font.pixelSize: Math.round(16 * root.unit) }
                        MouseArea { anchors.fill: parent; hoverEnabled: true; onEntered: root.chosen = parent.index; onClicked: root.actions[parent.index][1]() }
                    }
                }
            }
        }
    }
}
