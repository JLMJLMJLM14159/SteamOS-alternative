// SPDX-License-Identifier: GPL-2.0-or-later
// An app in the home screen's "Open now" row. Red when it needs attention, like in the side menu.
import QtQuick
import org.kde.kirigami as Kirigami
import org.kde.plasma.plasmoid

IconDelegate {
    id: delegate

    property var app // not "required", or the row can't tell which one is selected

    useIconColors: Plasmoid.configuration.coloredTiles
    icon.name: app.iconName
    text: app.name
    subtitle: app.attention ? "Needs attention" : ""

    Rectangle {
        visible: delegate.app.attention
        z: 1
        x: Math.round((delegate.width - width) / 2)
        width: delegate.cardWidth
        height: delegate.cardHeight
        scale: delegate.isCurrent ? 1.06 : 1
        radius: Kirigami.Units.cornerRadius * 2
        color: Qt.alpha("#a3262e", 0.45)
        border.width: delegate.isCurrent ? 4 : 2
        border.color: delegate.isCurrent ? Kirigami.Theme.highlightColor : "#e0505a"
    }
}
