// SPDX-License-Identifier: GPL-2.0-or-later
// Notification cards in the corner. They never take the focus, so games keep running.
import QtQuick
import org.kde.kirigami.primitives as Kirigami
import org.kde.layershell as LayerShell

Window {
    id: root

    LayerShell.Window.scope: "notification"
    LayerShell.Window.layer: LayerShell.Window.LayerOverlay
    LayerShell.Window.anchors: LayerShell.Window.AnchorTop | LayerShell.Window.AnchorRight
    LayerShell.Window.keyboardInteractivity: LayerShell.Window.KeyboardInteractivityNone
    LayerShell.Window.activateOnShow: false
    LayerShell.Window.exclusionZone: -1

    flags: Qt.FramelessWindowHint | Qt.WindowDoesNotAcceptFocus
    color: "transparent"
    width: Style.px(428)
    height: Math.max(1, column.implicitHeight + Style.px(48))
    visible: notifications.cards.length > 0

    Column {
        id: column
        x: Style.px(24)
        y: Style.px(24)
        width: Style.px(380)
        spacing: Style.px(10)
        Repeater {
            model: notifications.cards
            delegate: Rectangle {
                id: card
                required property var modelData
                width: column.width
                height: Math.max(Style.px(72), words.implicitHeight + Style.px(28))
                radius: Style.px(10)
                color: Style.panel
                Rectangle { width: Style.px(5); height: parent.height; radius: Style.px(2); color: "#c9343d" }
                Kirigami.Icon {
                    id: picture
                    x: Style.px(20); anchors.verticalCenter: parent.verticalCenter
                    width: Style.px(32); height: width
                    source: card.modelData.icon
                    fallback: "preferences-desktop-notification"
                }
                Column {
                    id: words
                    anchors { left: picture.right; leftMargin: Style.px(16); right: parent.right; rightMargin: Style.px(16); verticalCenter: parent.verticalCenter }
                    Label { width: parent.width; text: card.modelData.app; size: 13; color: Style.soft }
                    Label { width: parent.width; text: card.modelData.title; size: 17 }
                    Label { width: parent.width; text: card.modelData.text; size: 15; color: "#cdd5dd"; wrapMode: Text.Wrap; maximumLineCount: 2; visible: text.length > 0 }
                }
                MouseArea { anchors.fill: parent; onClicked: notifications.openCard(card.modelData.id) }
            }
        }
    }
}
