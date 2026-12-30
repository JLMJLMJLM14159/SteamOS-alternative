// SPDX-License-Identifier: GPL-2.0-or-later
// Every game in one full-screen grid.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

FocusScope {
    id: root

    function start() {
        grid.currentIndex = 0
        grid.forceActiveFocus()
        grid.positionViewAtBeginning()
    }
    function leave() { menu.page = "menu" }

    Keys.onEscapePressed: leave()
    Keys.onBackPressed: leave()
    Keys.onCancelPressed: leave()

    Rectangle { anchors.fill: parent; color: Style.solid; MouseArea { anchors.fill: parent; hoverEnabled: true } }
    Label { id: title; x: Style.px(48); y: Style.px(28); text: "Library"; size: 30; font.bold: true }
    Label {
        anchors.centerIn: parent
        visible: grid.count === 0
        horizontalAlignment: Text.AlignHCenter
        text: "No games yet.\nInstall one in Steam or a Minecraft launcher and it will show up here."
        color: Style.soft
    }
    GridView {
        id: grid
        anchors { fill: parent; leftMargin: Style.px(40); rightMargin: Style.px(40); topMargin: Style.px(84); bottomMargin: Style.px(20) }
        readonly property int columns: Math.max(1, Math.floor(width / Style.px(190)))
        cellWidth: Math.floor(width / columns)
        cellHeight: Style.px(250)
        clip: true
        focus: true
        model: menu.games
        keyNavigationEnabled: true
        boundsBehavior: Flickable.StopAtBounds
        Keys.onReturnPressed: event => { if (!event.isAutoRepeat && currentItem) menu.playGame(currentItem.key) }
        Keys.onEnterPressed: if (currentItem) menu.playGame(currentItem.key)
        Keys.onSpacePressed: if (currentItem) menu.playGame(currentItem.key)

        delegate: Item {
            id: tile
            required property int index
            required property string key
            required property string name
            required property var appIcon
            readonly property bool picture: typeof appIcon === "string" && appIcon.startsWith("/")
            width: grid.cellWidth
            height: grid.cellHeight
            Accessible.role: Accessible.Button
            Accessible.name: name
            Rectangle {
                anchors { fill: parent; margins: Style.px(8) }
                radius: Style.px(10)
                color: tile.GridView.isCurrentItem ? Style.focusFill : Style.card
                border.width: tile.GridView.isCurrentItem ? 3 : 0
                border.color: Style.focus
                Image {
                    visible: tile.picture
                    anchors { fill: parent; margins: Style.px(8); bottomMargin: Style.px(46) }
                    source: tile.picture ? "file://" + tile.appIcon.split("/").map(encodeURIComponent).join("/") : ""
                    sourceSize.height: Style.px(400)
                    fillMode: Image.PreserveAspectFit
                    asynchronous: true
                }
                Kirigami.Icon {
                    visible: !tile.picture
                    anchors { horizontalCenter: parent.horizontalCenter; top: parent.top; topMargin: Style.px(48) }
                    width: Style.px(96); height: width
                    source: tile.picture ? "" : tile.appIcon
                    fallback: "applications-games"
                }
                Label {
                    anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Style.px(10) }
                    horizontalAlignment: Text.AlignHCenter
                    text: tile.name
                    size: 16
                }
                MouseArea {
                    anchors.fill: parent
                    hoverEnabled: true
                    onPositionChanged: grid.currentIndex = tile.index
                    onClicked: menu.playGame(tile.key)
                }
            }
        }
    }
}
