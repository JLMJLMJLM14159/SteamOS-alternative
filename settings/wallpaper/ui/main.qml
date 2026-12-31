// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami
import org.consolesession.ui

SettingsPage {
    id: root
    title: "Wallpaper"

    readonly property int across: 3
    readonly property var all: [{path: "", url: "file:///usr/share/wallpapers/Vivid/contents/images/3840x2160.jxl", name: "Vivid"}].concat(kcm.pictures)

    SettingsNote {
        text: kcm.problem || (kcm.pictures.length > 0 ? "For the home screen and lock screen. Your own come from your Pictures and Downloads folders."
                                                     : "To use your own picture, save it in your Pictures or Downloads folder, then open this page again.")
    }
    Repeater {
        model: Math.ceil(root.all.length / root.across)
        // One row of pictures. Up and down move between rows, left and right along them.
        delegate: Item {
            id: row
            required property int index
            readonly property var shown: root.all.slice(index * root.across, (index + 1) * root.across)
            property int column: 0
            signal clicked()
            onClicked: kcm.choose(shown[column].path)

            Layout.fillWidth: true
            Layout.margins: Kirigami.Units.smallSpacing
            implicitHeight: (width - (root.across - 1) * line.spacing) / root.across * 9 / 16
            focusPolicy: Qt.StrongFocus
            Keys.onLeftPressed: event => { event.accepted = column > 0; if (event.accepted) --column }
            Keys.onRightPressed: event => { event.accepted = true; if (column < shown.length - 1) ++column }
            Keys.onReturnPressed: clicked()
            Keys.onEnterPressed: clicked()
            Keys.onSpacePressed: clicked()

            Row {
                id: line
                anchors.fill: parent
                spacing: Kirigami.Units.largeSpacing
                Repeater {
                    model: row.shown
                    delegate: Rectangle {
                        id: tile
                        required property int index
                        required property var modelData
                        readonly property bool focused: row.activeFocus && row.column === index
                        readonly property bool chosen: kcm.current === modelData.path
                        width: (line.width - (root.across - 1) * line.spacing) / root.across
                        height: line.height
                        radius: Kirigami.Units.cornerRadius
                        color: Kirigami.Theme.alternateBackgroundColor
                        Accessible.role: Accessible.Button
                        Accessible.name: modelData.name
                        Image {
                            anchors { fill: parent; margins: 3 }
                            source: tile.modelData.url
                            sourceSize: Qt.size(480, 480)
                            fillMode: Image.PreserveAspectCrop
                            autoTransform: true
                            asynchronous: true
                        }
                        Rectangle {
                            visible: tile.chosen
                            anchors { right: parent.right; top: parent.top; margins: Kirigami.Units.largeSpacing }
                            width: Kirigami.Units.gridUnit * 1.4
                            height: width
                            radius: width / 2
                            color: Kirigami.Theme.highlightColor
                            Kirigami.Icon { anchors.centerIn: parent; width: parent.width * 0.7; height: width; source: "checkmark-symbolic"; isMask: true; color: Kirigami.Theme.highlightedTextColor }
                        }
                        Rectangle {
                            anchors.fill: parent
                            radius: parent.radius
                            color: "transparent"
                            border.width: tile.focused ? 3 : 0
                            border.color: Kirigami.Theme.highlightColor
                        }
                        TapHandler { onTapped: { row.column = tile.index; row.forceActiveFocus(); row.clicked() } }
                    }
                }
            }
        }
    }
}
