// SPDX-License-Identifier: GPL-2.0-or-later
// A row that opens a list. options is a list of [text, value].
import QtQuick
import org.kde.bigscreen as Bigscreen

Bigscreen.ComboBoxDelegate {
    id: root
    property var options: []
    property var value
    signal picked(var value)

    function show() { currentIndex = options.findIndex(option => option[1] === value) }
    model: options.map(option => option[0])
    displayText: currentIndex < 0 ? "Custom" : options[currentIndex][0]
    onValueChanged: show()
    onOptionsChanged: show()
    Component.onCompleted: show()
    onActivated: index => {
        const choice = options[index][1]
        Qt.callLater(() => picked(choice)) // after the list has closed, as this may change the list
    }
}
