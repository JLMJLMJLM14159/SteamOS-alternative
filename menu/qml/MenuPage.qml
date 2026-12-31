// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import org.kde.kirigami.primitives as Kirigami

Page {
    id: root

    required property var confirm
    readonly property var current: apps.current
    readonly property bool hasCurrent: current.key !== undefined
    readonly property string kind: current.game ? "game" : "app"
    property date now: new Date()

    function playedFor() {
        const minutes = Math.max(0, Math.floor((now - current.since) / 60000))
        return minutes < 60 ? minutes + " min" : Math.floor(minutes / 60) + " h " + minutes % 60 + " min"
    }
    function askForceQuit(row, key, name) {
        confirm.ask(row, "Force quit " + name + "?", "It stops straight away and can't save anything. Use this if it's frozen.", "Force quit",
                    () => apps.forceQuit(key))
    }
    function start() {
        now = new Date()
        toTop()
        if (hasCurrent)
            card.forceActiveFocus()
        else
            home.forceActiveFocus()
    }

    onBack: menu.close()
    locked: confirm.visible

    Timer { running: menu.visible; interval: 1000; repeat: true; onTriggered: root.now = new Date() }

    fixedTop: [
        // Time, network, battery and power
        MenuRow {
            id: header
            height: Style.px(56)
            onActivated: menu.page = "power"
            Column {
                anchors { left: parent.left; verticalCenter: parent.verticalCenter }
                Label { text: Qt.formatTime(root.now, Qt.locale().timeFormat(Locale.ShortFormat)); size: 34 }
                Label { text: root.now.toLocaleDateString(Qt.locale(), "dddd, d MMMM"); size: 14; color: Style.soft }
            }
            Row {
                anchors { right: power.left; rightMargin: Style.px(14); verticalCenter: parent.verticalCenter }
                spacing: Style.px(9)
                Kirigami.Icon {
                    visible: system.network.length > 0
                    width: Style.px(24); height: width; isMask: true; color: Style.text
                    source: ({ wifi: "network-wireless-symbolic", wired: "network-wired-symbolic" })[system.network] || "network-disconnect-symbolic"
                }
                Kirigami.Icon {
                    visible: system.battery >= 0
                    width: Style.px(24); height: width; isMask: true; color: Style.text
                    source: "battery-" + String(Math.round(system.battery / 10) * 10).padStart(3, "0") + (system.charging ? "-charging" : "") + "-symbolic"
                }
                Label { visible: system.battery >= 0; text: system.battery + "%"; size: 14; height: Style.px(24) }
            }
            Cell { id: power; row: header; index: 0; width: Style.px(40); height: width; icon: "system-shutdown-symbolic"
                   anchors { right: parent.right; verticalCenter: parent.verticalCenter } }
        },
        StatusRow {},
        FavouritesRow {},
        Item { width: 1; height: Style.px(4) },

        // What you were using
        MenuRow {
            id: card
            visible: root.hasCurrent
            height: Style.px(148)
            cells: 3
            onActivated: cell => {
                if (cell === 0)
                    menu.close()
                else if (cell === 1)
                    apps.close(root.current.key)
                else
                    root.askForceQuit(card, root.current.key, root.current.name)
            }
            Rectangle { anchors.fill: parent; radius: Style.px(10); color: Style.card }
            Kirigami.Icon { id: art; x: Style.px(12); y: Style.px(12); width: Style.px(72); height: width; source: root.current.icon; fallback: "application-x-executable" }
            Column {
                anchors { left: art.right; leftMargin: Style.px(12); right: parent.right; rightMargin: Style.px(12); verticalCenter: art.verticalCenter }
                Label { text: root.current.game ? "PLAYING NOW" : "OPEN NOW"; size: 11; color: "#7cc4f0" }
                Label { width: parent.width; text: root.current.name || ""; size: 20; font.bold: true }
                Label { text: root.hasCurrent ? root.playedFor() : ""; size: 14; color: Style.soft }
            }
            Item {
                id: cardButtons
                anchors { left: parent.left; right: parent.right; bottom: parent.bottom; margins: Style.px(12) }
                height: Style.px(41)
                readonly property real wide: (width - Style.px(64)) / 2
                Cell { row: card; index: 0; label: "Resume"; width: cardButtons.wide; height: parent.height; fill: Style.button }
                Cell { row: card; index: 1; label: "Close " + root.kind; x: cardButtons.wide + Style.px(10); width: cardButtons.wide; height: parent.height; fill: Style.button }
                Cell { row: card; index: 2; icon: "qrc:/qt/qml/org/consolesession/menu/icons/force-quit.svg"; hint: "Force quit"; anchors.right: parent.right; width: Style.px(44); height: parent.height; fill: Style.button }
            }
        }
    ]

    Heading { text: "Open apps"; visible: apps.open.count > 0 }
    Repeater {
        model: apps.open
        delegate: AppRow {
            id: appRow
            required property string key
            required name
            required appIcon
            required attention
            required current
            onActivated: cell => cell === 0 ? menu.openApp(key) : cell === 1 ? apps.close(key) : root.askForceQuit(appRow, key, name)
        }
    }
    Heading { text: "In the background"; visible: apps.background.count > 0 }
    Repeater {
        model: apps.background
        delegate: AppRow {
            id: appRow
            required property string key
            required name
            required appIcon
            required attention
            onActivated: cell => cell === 0 ? menu.openApp(key) : cell === 1 ? apps.close(key) : root.askForceQuit(appRow, key, name)
        }
    }

    fixedBottom: [
        Line {},
        LinkRow { id: home; label: "Home"; icon: "go-home-symbolic"; onActivated: menu.goHome() },
        LinkRow { label: "Apps"; icon: "view-app-grid-symbolic"; onActivated: menu.page = "apps" },
        LinkRow {
            visible: notifications.missed.length > 0
            label: "Notifications"
            icon: "preferences-desktop-notification-symbolic"
            note: notifications.missed.length
            onActivated: menu.page = "notifications"
        },
        LinkRow { label: "Settings"; icon: "configure-symbolic"; arrow: true; onActivated: menu.openSettings() },
        Line {},
        SwitchRow {},

        MenuRow {
            id: music
            visible: system.music.title !== undefined
            height: Style.px(42)
            cells: 3
            // Start on play/pause, the middle button.
            onActiveFocusChanged: if (activeFocus) cell = 1
            onActivated: cell => system.musicAction(["Previous", "PlayPause", "Next"][cell])
            Column {
                anchors { left: parent.left; leftMargin: Style.px(12); right: buttons.left; rightMargin: Style.px(8); verticalCenter: parent.verticalCenter }
                Label { width: parent.width; text: system.music.title || ""; size: 15 }
                Label { width: parent.width; text: system.music.artist || ""; size: 12; color: Style.soft; visible: text.length > 0 }
            }
            Row {
                id: buttons
                anchors { right: parent.right; verticalCenter: parent.verticalCenter }
                spacing: Style.px(8)
                Repeater {
                    model: ["media-skip-backward-symbolic", system.music.playing ? "media-playback-pause-symbolic" : "media-playback-start-symbolic", "media-skip-forward-symbolic"]
                    delegate: Cell {
                        required property string modelData
                        row: music
                        icon: modelData
                        width: Style.px(34); height: width
                    }
                }
            }
        },
        SliderRow {
            visible: sound.available
            icon: "audio-volume-high-symbolic"
            arrow: true
            value: sound.volume
            onMoved: value => sound.volume = value
            onActivated: menu.page = "sound"
            Accessible.name: "Volume"
        },
        SliderRow {
            visible: system.brightness >= 0
            icon: "brightness-high-symbolic"
            value: system.brightness
            onMoved: value => system.brightness = value
            Accessible.name: "Brightness"
        }
    ]
}
