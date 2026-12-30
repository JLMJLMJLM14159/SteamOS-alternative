// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.bigscreen as Bigscreen

Bigscreen.ScrollablePage {
    id: root

    readonly property bool running: kcm.settings.apps !== undefined
    readonly property var appList: kcm.settings.apps || []

    title: "Notifications"
    background: null
    leftPadding: Kirigami.Units.smallSpacing
    rightPadding: Kirigami.Units.smallSpacing
    topPadding: Kirigami.Units.smallSpacing
    bottomPadding: Kirigami.Units.smallSpacing

    onActiveFocusChanged: if (activeFocus) quiet.forceActiveFocus()

    ColumnLayout {
        spacing: 0
        KeyNavigation.left: root.KeyNavigation.left

        QQC2.Label {
            visible: !root.running
            Layout.fillWidth: true
            wrapMode: Text.Wrap
            text: "The side menu isn't running, so these settings can't be changed right now."
        }
        Bigscreen.SwitchDelegate {
            id: quiet
            Layout.fillWidth: true
            enabled: root.running
            text: "Do not disturb"
            description: "No pop-ups at all. Apps still turn red in the side menu"
            checked: kcm.settings.quiet === true
            onToggled: kcm.set("quiet", checked)
            KeyNavigation.down: inGames
        }
        Bigscreen.SwitchDelegate {
            id: inGames
            Layout.fillWidth: true
            enabled: root.running
            text: "Show pop-ups during games"
            description: "When off, they still arrive below"
            checked: kcm.settings.inGames === true
            onToggled: kcm.set("inGames", checked)
            KeyNavigation.down: outsideGames
        }
        Bigscreen.SwitchDelegate {
            id: outsideGames
            Layout.fillWidth: true
            enabled: root.running
            text: "Show pop-ups at other times"
            checked: kcm.settings.outsideGames === true
            onToggled: kcm.set("outsideGames", checked)
            KeyNavigation.down: apps.count ? apps.itemAt(0) : null
        }
        QQC2.Label {
            visible: apps.count > 0
            text: "Allow pop-ups from"
            font.pixelSize: Bigscreen.Units.headingFontPixelSize
            Layout.topMargin: Kirigami.Units.gridUnit
            Layout.bottomMargin: Kirigami.Units.gridUnit
        }
        Repeater {
            id: apps
            model: root.appList
            delegate: Bigscreen.SwitchDelegate {
                required property int index
                required property var modelData
                Layout.fillWidth: true
                text: modelData.name
                checked: modelData.on
                onToggled: kcm.set("app:" + modelData.key, checked)
                KeyNavigation.down: index + 1 < apps.count ? apps.itemAt(index + 1) : recent.count ? recent.itemAt(0) : null
            }
        }
        QQC2.Label {
            text: "Recent"
            font.pixelSize: Bigscreen.Units.headingFontPixelSize
            Layout.topMargin: Kirigami.Units.gridUnit
            Layout.bottomMargin: Kirigami.Units.gridUnit
        }
        QQC2.Label {
            visible: recent.count === 0
            text: "Nothing yet"
        }
        Repeater {
            id: recent
            model: kcm.recent
            delegate: Bigscreen.TextDelegate {
                required property int index
                required property var modelData
                Layout.fillWidth: true
                icon.name: modelData.icon
                text: modelData.app + " · " + Qt.formatTime(new Date(modelData.time), Qt.locale().timeFormat(Locale.ShortFormat))
                description: modelData.title + (modelData.text ? ": " + modelData.text.replace(/\n/g, " ") : "")
                KeyNavigation.down: index + 1 < recent.count ? recent.itemAt(index + 1) : null
            }
        }
    }
}
