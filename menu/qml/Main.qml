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
        LayerShell.Window.layer: LayerShell.Window.LayerOverlay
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

            function start() {
                forceActiveFocus()
                if (menu.page === "library")
                    library.start()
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
                visible: menu.page !== "library"
                NumberAnimation on x { id: slide; from: -panel.width; to: 0; duration: 160; easing.type: Easing.OutCubic }
                MouseArea { anchors.fill: parent } // keeps clicks on the panel from closing it

                Item {
                    anchors { fill: parent; margins: Style.px(20); topMargin: Style.px(16); bottomMargin: Style.px(48) }
                    MenuPage { id: mainPage; anchors.fill: parent; visible: menu.page === "menu"; confirm: confirm }
                    SoundPage { id: soundPage; anchors.fill: parent; visible: menu.page === "sound" }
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
                            model: [["A", "Select"], ["B", confirm.visible ? "Cancel" : menu.page !== "menu" ? "Back" : !mainPage.hasCurrent ? "Close menu" : apps.current.game ? "Back to game" : "Back to app"]]
                            delegate: Row {
                                required property var modelData
                                spacing: Style.px(7)
                                Rectangle {
                                    width: Style.px(22); height: width; radius: width / 2; color: "#e6ebf0"
                                    Label { anchors.centerIn: parent; text: modelData[0]; size: 12; font.bold: true; color: Style.footer }
                                }
                                Label { text: modelData[1]; size: 14; height: Style.px(22) }
                            }
                        }
                    }
                }
            }
            LibraryPage { id: library; anchors.fill: parent; visible: menu.page === "library" }
            Confirm { id: confirm }
        }
        Connections {
            target: menu
            function onPageChanged() { if (menu.visible) Qt.callLater(content.start) }
        }
    }
}
