// SPDX-License-Identifier: GPL-2.0-or-later
// How the update is going, then how it went.
import QtQuick
import QtQuick.Layouts
import org.kde.kirigami as Kirigami

Rectangle {
    id: root
    property date time: new Date()
    readonly property int minutes: isNaN(kcm.started) ? 0 : Math.max(0, Math.floor((time - kcm.started) / 60000))

    Layout.fillWidth: true
    Layout.margins: Kirigami.Units.smallSpacing
    implicitHeight: column.implicitHeight + Kirigami.Units.gridUnit * 2
    radius: Kirigami.Units.cornerRadius
    color: Kirigami.Theme.alternateBackgroundColor

    Timer { interval: 10000; repeat: true; running: kcm.updating && root.visible; triggeredOnStart: true; onTriggered: root.time = new Date() }

    component Line: Text {
        Layout.fillWidth: true
        color: Kirigami.Theme.textColor
        font.pixelSize: Math.round(Kirigami.Units.gridUnit * 0.8)
        wrapMode: Text.Wrap
        textFormat: Text.PlainText
    }

    ColumnLayout {
        id: column
        anchors { left: parent.left; right: parent.right; top: parent.top; margins: Kirigami.Units.gridUnit }
        spacing: Kirigami.Units.smallSpacing * 2

        RowLayout {
            Line {
                text: kcm.updating ? kcm.now : kcm.problem.length > 0 ? "The update didn't fully work" : kcm.status
                font.pixelSize: Math.round(Kirigami.Units.gridUnit * 1.1)
                font.bold: true
            }
            Line { visible: kcm.updating; Layout.fillWidth: false; text: kcm.percent + "%"; font.pixelSize: Math.round(Kirigami.Units.gridUnit * 1.1) }
        }
        Rectangle {
            visible: kcm.updating
            Layout.fillWidth: true
            implicitHeight: Math.round(Kirigami.Units.gridUnit * 0.4)
            radius: height / 2
            color: Qt.alpha(Kirigami.Theme.textColor, 0.15)
            Rectangle {
                width: Math.max(height, parent.width * kcm.percent / 100)
                height: parent.height
                radius: height / 2
                color: Kirigami.Theme.highlightColor
                Behavior on width { NumberAnimation { duration: 400; easing.type: Easing.OutCubic } }
            }
        }
        Line {
            visible: kcm.updating
            opacity: 0.75
            text: [kcm.detail, root.minutes > 0 ? "Running for " + root.minutes + " min" : "Just started"].filter(part => part.length > 0).join(" · ")
        }
        Line { visible: !kcm.updating && kcm.problem.length > 0; text: kcm.problem; color: Kirigami.Theme.negativeTextColor }
        Line { visible: !kcm.updating && kcm.problem.length > 0 && kcm.status.length > 0; text: kcm.status }
        Repeater {
            model: kcm.updating ? kcm.steps : []
            delegate: RowLayout {
                id: step
                required property var modelData
                spacing: Kirigami.Units.largeSpacing
                opacity: modelData.state === "waiting" ? 0.5 : 1
                Kirigami.Icon {
                    implicitWidth: Kirigami.Units.iconSizes.small
                    implicitHeight: implicitWidth
                    isMask: true
                    color: step.modelData.state === "failed" ? Kirigami.Theme.negativeTextColor : step.modelData.state === "done" ? Kirigami.Theme.positiveTextColor : Kirigami.Theme.textColor
                    source: ({done: "checkmark-symbolic", failed: "dialog-error-symbolic", running: "view-refresh-symbolic"})[step.modelData.state] ?? "clock-symbolic"
                    RotationAnimator on rotation { running: step.modelData.state === "running" && root.visible; from: 0; to: 360; duration: 1500; loops: Animation.Infinite }
                }
                Line { text: step.modelData.name }
                Line {
                    Layout.fillWidth: false
                    opacity: 0.75
                    text: ({done: "Done", failed: "Didn't work", running: "In progress"})[step.modelData.state] ?? "Waiting"
                }
            }
        }
        Repeater {
            model: kcm.updating ? [] : kcm.news
            delegate: Line { required property string modelData; text: "•  " + modelData }
        }
    }
}
