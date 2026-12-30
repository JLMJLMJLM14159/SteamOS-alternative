// SPDX-License-Identifier: GPL-2.0-or-later
// The side menu's colours (see menu/qml/Style.qml), shared by the login, lock, power and loading screens.
pragma Singleton
import QtQuick

QtObject {
    readonly property color panel: "#f51b1f25"
    readonly property color solid: "#1b1f25"
    readonly property color footer: "#14171c"
    readonly property color card: "#2a3038"
    readonly property color dialog: "#262c34"
    readonly property color button: "#39414b"
    readonly property color focus: "#3daee9"
    readonly property color focusFill: "#21465a"
    readonly property color warning: "#ff9ca1"
    readonly property color text: "#eef2f6"
    readonly property color soft: "#aab4bf"
    readonly property color line: "#363d46"

    // Sizes were drawn for a screen 800 high.
    function unitFor(width, height) { return Math.max(0.6, Math.min(height / 800, width / 900)) }
}
