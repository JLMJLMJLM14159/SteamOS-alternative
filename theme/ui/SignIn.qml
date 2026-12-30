// SPDX-License-Identifier: GPL-2.0-or-later
// The panel on the left of the login and lock screens. It only collects the password; KDE checks it.
import QtQuick
import org.kde.kirigami.primitives as Kirigami

FocusScope {
    id: root

    property string userName // shown
    property string userIcon
    property string message
    property bool needsPassword: true
    property bool askName: false
    property bool busy: false
    property bool capsLock: false
    property bool controller: true // the login page has no controller support, so it shows the Enter key instead
    property string actionLabel: "Unlock"
    property list<QtObject> rows // SignInRow-like: icon, label, value, shown, run()
    property alias password: passwordBox.text
    property alias typedName: nameBox.text
    readonly property real unit: Style.unitFor(width, height)
    signal submitted()
    signal typed()

    function start() {
        (askName && !nameBox.text ? nameBox : needsPassword ? passwordBox : submit).forceActiveFocus()
    }
    function clear() { passwordBox.text = "" }
    function rejected() {
        clear()
        start()
        shake.restart()
    }
    function send() {
        if (!busy && (!askName || nameBox.text.length > 0))
            submitted()
    }

    Keys.onPressed: typed()

    property date now: new Date()
    Timer { running: root.visible; interval: 1000; repeat: true; triggeredOnStart: true; onTriggered: root.now = new Date() }

    component Field: TextInput {
        id: field
        property string hint
        width: parent.width
        height: 44 * root.unit
        leftPadding: 14 * root.unit
        rightPadding: leftPadding
        verticalAlignment: TextInput.AlignVCenter
        color: Style.text
        selectionColor: Style.focus
        font.pixelSize: Math.round(18 * root.unit)
        clip: true
        activeFocusOnTab: visible && enabled
        enabled: !root.busy
        selectByMouse: true
        Accessible.role: Accessible.EditableText
        Accessible.name: hint
        Keys.onUpPressed: if (field === passwordBox && root.askName) nameBox.forceActiveFocus(Qt.BacktabFocusReason) // never wraps round to Shut down
        Keys.onDownPressed: nextItemInFocusChain(true).forceActiveFocus(Qt.TabFocusReason)
        Rectangle {
            z: -1
            anchors.fill: parent
            radius: 8 * root.unit
            color: Style.footer
            border.width: field.activeFocus ? 2 : 1
            border.color: field.activeFocus ? Style.focus : Style.line
        }
        Words { visible: !field.text && !field.preeditText; anchors.verticalCenter: parent.verticalCenter; x: field.leftPadding; unit: root.unit; color: Style.soft; text: field.hint }
    }

    Rectangle {
        id: panel
        width: Math.min(parent.width, 404 * root.unit)
        height: parent.height
        color: Style.panel

        Column {
            id: top
            anchors { left: parent.left; right: parent.right; top: parent.top; margins: 20 * root.unit }
            spacing: 10 * root.unit
            Column {
                width: parent.width
                Words { unit: root.unit; size: 34; text: Qt.formatTime(root.now, Qt.locale().timeFormat(Locale.ShortFormat)) }
                Words { unit: root.unit; size: 14; color: Style.soft; text: root.now.toLocaleDateString(Qt.locale(), "dddd, d MMMM") }
            }
            Rectangle {
                id: card
                width: parent.width
                height: form.implicitHeight + 28 * root.unit
                radius: 10 * root.unit
                color: Style.card
                transform: Translate { id: offset }
                SequentialAnimation {
                    id: shake
                    loops: 2
                    NumberAnimation { target: offset; property: "x"; to: 10; duration: 50 }
                    NumberAnimation { target: offset; property: "x"; to: -10; duration: 80 }
                    NumberAnimation { target: offset; property: "x"; to: 0; duration: 50 }
                }
                Column {
                    id: form
                    anchors { left: parent.left; right: parent.right; top: parent.top; margins: 14 * root.unit }
                    spacing: 12 * root.unit
                    Row {
                        visible: !root.askName
                        width: parent.width
                        spacing: 12 * root.unit
                        Item {
                            width: 56 * root.unit; height: width
                            Image { id: face; anchors.fill: parent; source: root.userIcon; sourceSize: Qt.size(128, 128); fillMode: Image.PreserveAspectCrop; visible: status === Image.Ready }
                            Kirigami.Icon { anchors.fill: parent; visible: !face.visible; source: "user-identity"; isMask: true; color: Style.soft }
                        }
                        Words { width: parent.width - 68 * root.unit; anchors.verticalCenter: parent.verticalCenter; unit: root.unit; size: 22; font.bold: true; text: root.userName }
                    }
                    Field { id: nameBox; visible: root.askName; hint: "User name"; onAccepted: passwordBox.forceActiveFocus() }
                    Field {
                        id: passwordBox
                        visible: root.needsPassword || root.askName
                        hint: "Password"
                        echoMode: TextInput.Password
                        inputMethodHints: Qt.ImhSensitiveData | Qt.ImhNoPredictiveText | Qt.ImhNoAutoUppercase
                        onAccepted: root.send()
                    }
                    Pressable {
                        id: submit
                        unit: root.unit
                        width: parent.width; height: 42 * root.unit
                        fill: Style.button
                        enabled: !root.busy
                        label: root.busy ? "Checking…" : root.actionLabel
                        onPressed: root.send()
                        Words { anchors.centerIn: parent; unit: root.unit; size: 16; text: submit.label }
                    }
                    Words {
                        width: parent.width
                        visible: text.length > 0
                        unit: root.unit; size: 15
                        wrapMode: Text.Wrap
                        color: Style.warning
                        text: root.message || (root.capsLock ? "Caps Lock is on" : "")
                    }
                }
            }
        }
        Column {
            anchors { left: parent.left; right: parent.right; bottom: footer.top; margins: 20 * root.unit; bottomMargin: 10 * root.unit }
            Repeater {
                model: root.rows
                delegate: ActionRow {
                    required property var modelData
                    width: parent.width
                    unit: root.unit
                    visible: modelData.shown
                    enabled: !root.busy
                    icon: modelData.icon
                    label: modelData.label
                    value: modelData.value
                    onPressed: modelData.run()
                }
            }
        }
        Rectangle {
            id: footer
            anchors { left: parent.left; right: parent.right; bottom: parent.bottom }
            height: 44 * root.unit
            color: Style.footer
            Row {
                anchors { left: parent.left; leftMargin: 20 * root.unit; verticalCenter: parent.verticalCenter }
                spacing: 7 * root.unit
                Rectangle {
                    width: 22 * root.unit; height: width; radius: width / 2; color: "#e6ebf0"
                    Words { anchors.centerIn: parent; unit: root.unit; size: 12; font.bold: true; color: Style.footer; text: root.controller ? "A" : "↵" }
                }
                Words { unit: root.unit; size: 14; height: 22 * root.unit; verticalAlignment: Text.AlignVCenter; text: "Select" }
            }
        }
    }
}
