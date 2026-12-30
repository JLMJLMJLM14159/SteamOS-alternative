// SPDX-License-Identifier: GPL-2.0-or-later
pragma Singleton
import QtQuick

QtObject {
    // Sizes were drawn for a screen 800 high; everything grows with bigger screens.
    property real unit: 1
    function px(size) { return Math.round(size * unit) }

    readonly property color panel: "#f51b1f25"
    readonly property color solid: "#1b1f25"
    readonly property color footer: "#14171c"
    readonly property color card: "#2a3038"
    readonly property color button: "#39414b"
    readonly property color focus: "#3daee9"
    readonly property color focusFill: "#21465a"
    readonly property color attention: "#a3262e"
    readonly property color attentionButton: "#7f1d24"
    readonly property color danger: "#8f2f35"
    readonly property color text: "#eef2f6"
    readonly property color soft: "#aab4bf"
    readonly property color line: "#363d46"
}
