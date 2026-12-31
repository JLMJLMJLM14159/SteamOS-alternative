// SPDX-License-Identifier: GPL-2.0-or-later
// What you can do with one app. Opens over the home screen, or over the Apps page and side menu.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

FocusScope {
    id: root

    required property var confirm
    readonly property var app: menu.options
    readonly property bool showing: app.name !== undefined
    readonly property bool isApp: app.key !== undefined
    readonly property bool running: app.running !== undefined
    property var cameFrom: null
    property int cameFromCell: 0

    visible: showing
    anchors.fill: parent

    onShowingChanged: {
        if (showing) {
            // Remember where you were, to go back there
            cameFrom = menu.page === "options" ? null : Window.activeFocusItem
            cameFromCell = cameFrom?.cell ?? 0
            start()
        } else {
            if (cameFrom && cameFrom.visible) {
                cameFrom.forceActiveFocus()
                if (cameFrom.cell !== undefined)
                    cameFrom.cell = cameFromCell
            }
            cameFrom = null
        }
    }
    function start() { rows.focusFirst() }

    Rectangle {
        anchors.fill: parent
        color: menu.page === "options" ? "transparent" : "#aa000000" // the window is already dark over the home screen
        MouseArea { anchors.fill: parent; hoverEnabled: true; acceptedButtons: Qt.LeftButton | Qt.RightButton; onClicked: menu.closeOptions() }
    }
    Rectangle {
        anchors.centerIn: parent
        width: Style.px(400)
        height: Math.min(root.height - Style.px(40), rows.implicitHeight + Style.px(40))
        radius: Style.px(14)
        color: "#262c34"
        MouseArea { anchors.fill: parent; acceptedButtons: Qt.LeftButton | Qt.RightButton }

        Page {
            id: rows
            anchors { fill: parent; margins: Style.px(20) }
            locked: root.confirm.visible || !root.showing
            onBack: menu.closeOptions()

            fixedTop: [
                Item {
                    readonly property bool isMenuRow: false
                    width: parent.width
                    height: Style.px(64)
                    Kirigami.Icon { id: picture; width: Style.px(48); height: width; source: root.app.icon ?? ""; fallback: "application-x-executable" }
                    Label {
                        anchors { left: picture.right; leftMargin: Style.px(14); right: parent.right; verticalCenter: picture.verticalCenter }
                        text: root.app.name ?? ""
                        size: 22
                        font.bold: true
                    }
                }
            ]
            LinkRow {
                label: root.app.open ? "Switch to it" : "Open"
                icon: "media-playback-start-symbolic"
                onActivated: root.running ? menu.openApp(root.app.running) : menu.startApp(root.app.key)
            }
            LinkRow {
                visible: root.running
                label: "Close"
                icon: "window-close-symbolic"
                onActivated: { apps.close(root.app.running); menu.closeOptions() }
            }
            LinkRow {
                id: force
                visible: root.running
                label: "Force quit"
                icon: "qrc:/qt/qml/org/consolesession/menu/icons/force-quit.svg"
                onActivated: {
                    const key = root.app.running
                    root.confirm.ask(force, "Force quit " + root.app.name + "?", "It stops straight away and can't save anything. Use this if it's frozen.", "Force quit",
                                     () => { apps.forceQuit(key); menu.closeOptions() })
                }
            }
            LinkRow {
                visible: root.isApp
                label: root.app.favourite ? "Remove from favourites" : "Add to favourites"
                icon: root.app.favourite ? "list-remove-symbolic" : "list-add-symbolic"
                onActivated: catalog.toggleFavourite(root.app.key)
            }
            MenuRow {
                id: move
                visible: !!root.app.canMove
                height: Style.px(38)
                cells: 2
                onActivated: cell => menu.moveFavourite(cell === 0 ? -1 : 1)
                Label { anchors { left: parent.left; leftMargin: Style.px(50); verticalCenter: parent.verticalCenter } text: "Move in favourites" }
                Row {
                    anchors { right: parent.right; rightMargin: Style.px(8); verticalCenter: parent.verticalCenter }
                    spacing: Style.px(8)
                    Cell { row: move; index: 0; icon: "go-previous-symbolic"; hint: "Left"; width: Style.px(44); height: Style.px(32); fill: Style.button }
                    Cell { row: move; index: 1; icon: "go-next-symbolic"; hint: "Right"; width: Style.px(44); height: Style.px(32); fill: Style.button }
                }
            }
            LinkRow {
                id: remove
                visible: !!root.app.canUninstall
                label: "Uninstall"
                icon: "edit-delete-symbolic"
                // Steam asks its own question
                onActivated: root.app.key.startsWith("console-library-steam-") ? menu.uninstall()
                    : root.confirm.ask(remove, "Uninstall " + root.app.name + "?", "Your saved data for it is kept, in case you install it again.", "Uninstall", () => menu.uninstall())
            }
        }
    }
}
