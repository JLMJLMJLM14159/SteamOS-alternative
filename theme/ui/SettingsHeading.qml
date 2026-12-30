// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick
import QtQuick.Layouts
import QtQuick.Controls as QQC2
import org.kde.kirigami as Kirigami
import org.kde.bigscreen as Bigscreen

QQC2.Label {
    font.pixelSize: Bigscreen.Units.headingFontPixelSize
    Layout.topMargin: Kirigami.Units.gridUnit
    Layout.bottomMargin: Kirigami.Units.gridUnit
}
