// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

QtObject {
    property string icon
    property string label
    property string value
    property bool shown: true
    signal triggered()
    function run() { triggered() }
}
