// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami

QQC2.Label {
    Layout.fillWidth: true
    Layout.margins: Kirigami.Units.largeSpacing
    wrapMode: Text.Wrap
    color: Kirigami.Theme.disabledTextColor
    textFormat: Text.PlainText
}
