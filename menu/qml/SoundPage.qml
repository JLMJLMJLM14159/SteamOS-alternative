// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Page {
    id: root
    onBack: menu.page = "menu"

    PageTitle { text: "Sound" }
    Heading { text: "Speaker"; visible: speakers.count > 0 }
    Repeater {
        id: speakers
        model: sound.speakers
        delegate: LinkRow {
            required property var modelData
            label: modelData.name
            icon: "audio-volume-high-symbolic"
            chosen: modelData.chosen
            onActivated: { sound.chooseSpeaker(modelData.index); Qt.callLater(root.move, 0) }
        }
    }
    Heading { text: "Microphone"; visible: microphones.count > 0 }
    Repeater {
        id: microphones
        model: sound.microphones
        delegate: LinkRow {
            required property var modelData
            label: modelData.name
            icon: "audio-input-microphone-symbolic"
            chosen: modelData.chosen
            onActivated: { sound.chooseMicrophone(modelData.index); Qt.callLater(root.move, 0) }
        }
    }
    Heading { text: "App volume" }
    Repeater {
        model: sound.apps
        delegate: SliderRow {
            required property var modelData
            label: modelData.name
            icon: modelData.icon
            maskIcon: false
            value: modelData.volume
            onMoved: value => modelData.volume = value
        }
    }
    Label { visible: sound.apps.length === 0; text: "Nothing is playing sound right now."; size: 15; color: Style.soft; leftPadding: Style.px(12) }
}
