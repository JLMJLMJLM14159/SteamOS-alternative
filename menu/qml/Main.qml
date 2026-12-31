// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.layershell as LayerShell

QtObject {
    id: root

    property Window cards: Cards {}
    property Window menuWindow: Window {
        id: window
        objectName: "menuWindow"

        LayerShell.Window.scope: "side-menu"
        // The on-screen keyboard has to fit on top while there's something to type in.
        LayerShell.Window.layer: menu.page === "apps" && appsPage.typing ? LayerShell.Window.LayerTop : LayerShell.Window.LayerOverlay
        LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorBottom | LayerShell.Window.AnchorLeft | LayerShell.Window.AnchorRight
        // Taking the keyboard tells the app behind that it is no longer the selected one.
        LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityExclusive
        LayerShell.Window.exclusionZone: -1

        flags: Qt.FramelessWindowHint
        color: "#77000000"
        width: 1280
        height: 800
        visible: menu.visible
        onHeightChanged: Style.unit = Math.max(0.6, Math.min(height / 800, width / 900))
        onVisibleChanged: if (visible) { slide.restart(); Qt.callLater(content.start) } else confirm.finish(false)

        FocusScope {
            id: content
            anchors.fill: parent
            focus: true

            // Typing anywhere in the menu searches the apps. The Apps page takes its own typing.
            Keys.onPressed: event => {
                if (confirm.visible || options.visible || event.text.length !== 1 || event.text < " " || event.text === "\x7f"
                    || event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier))
                    return
                menu.Search(event.text)
                event.accepted = true
            }

            function start() {
                forceActiveFocus()
                if (menu.page === "apps")
                    appsPage.start()
                else if (menu.page === "options")
                    options.start()
                else if (menu.page === "notifications")
                    notificationsPage.focusFirst()
                else if (menu.page === "sound")
                    soundPage.focusFirst()
                else if (menu.page === "power")
                    powerPage.focusFirst()
                else
                    mainPage.start()
            }

            MouseArea { anchors.fill: parent; onClicked: menu.close() }

            Rectangle {
                id: panel
                width: Math.min(parent.width, Style.px(404))
                height: parent.height
                color: Style.panel
                visible: menu.page !== "apps" && menu.page !== "options"
                NumberAnimation on x { id: slide; from: -panel.width; to: 0; duration: 160; easing.type: Easing.OutCubic }
                MouseArea { anchors.fill: parent } // keeps clicks on the panel from closing it

                Item {
                    anchors { fill: parent; margins: Style.px(20); topMargin: Style.px(16); bottomMargin: Style.px(48) }
                    MenuPage { id: mainPage; anchors.fill: parent; visible: menu.page === "menu"; confirm: confirm }
                    SoundPage { id: soundPage; anchors.fill: parent; visible: menu.page === "sound" }
                    NotificationsPage { id: notificationsPage; anchors.fill: parent; visible: menu.page === "notifications" }
                    PowerPage { id: powerPage; anchors.fill: parent; visible: menu.page === "power"; confirm: confirm }
                }
                Rectangle {
                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
                    height: Style.px(44)
                    color: Style.footer
                    Row {
                        anchors { left: parent.left; leftMargin: Style.px(20); verticalCenter: parent.verticalCenter }
                        spacing: Style.px(20)
                        Repeater {
                            model: [["A", "Select"], ["B", confirm.visible || options.visible ? "Cancel" : menu.page !== "menu" ? "Back" : !mainPage.hasCurrent ? "Close menu" : apps.current.game ? "Back to game" : "Back to app"]]
                            delegate: Hint { required property var modelData; button: modelData[0]; text: modelData[1] }
                        }
                    }
                }
            }
            AppsPage { id: appsPage; anchors.fill: parent; visible: menu.page === "apps" }
            Options { id: options; confirm: confirm }
            Confirm { id: confirm }
        }
        Connections {
            target: menu
            function onPageChanged() { if (menu.visible) Qt.callLater(content.start) }
        }
    }
}
