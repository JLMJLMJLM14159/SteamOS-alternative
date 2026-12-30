// SPDX-License-Identifier: GPL-2.0-or-later
// Login page in the side menu's style. It replaces only the page in KDE's own login program, which still
// lists the users, checks the password and starts the session.
import QtQuick
import org.kde.plasma.private.keyboardindicator as KeyboardIndicator
import org.kde.plasma.login as PlasmaLogin
import org.consolesession.ui

Item {
    id: root

    readonly property var greeter: PlasmaLogin.GreeterState
    readonly property var user: people.count > 0 && greeter.userListIndex < people.count ? people.objectAt(greeter.userListIndex) : null
    property bool typeName: people.count === 0

    Instantiator {
        id: people
        model: PlasmaLogin.UserModel
        delegate: QtObject {
            required property string name
            required property string realName
            required property string icon
            required property bool needsPassword
        }
    }
    Instantiator {
        id: sessions
        model: PlasmaLogin.SessionModel
        delegate: QtObject { required property string display }
    }

    function submit() {
        const model = PlasmaLogin.SessionModel
        const index = model.index(greeter.sessionIndex, 0)
        const name = typeName ? panel.typedName : user.name
        const password = panel.password
        panel.message = ""
        panel.busy = true
        // KDE 6.7 wants the session here; later versions look it up themselves and ignore it.
        greeter.handleLoginRequest(name, password, model.data(index, model.TypeRole), model.data(index, model.FileNameRole))
    }

    Component.onCompleted: panel.start()

    Connections {
        target: PlasmaLogin.Authenticator
        ignoreUnknownSignals: true
        function onInformationMessage(message) { panel.message = message }
        function onLoginFailed() {
            panel.busy = false
            panel.message = "Wrong password. Try again."
            panel.rejected()
        }
        function onLoginSucceeded() { panel.clear() }
    }
    //@EVENTS@ (patch-source.py puts the version's own way of noticing key presses here)

    KeyboardIndicator.KeyState { id: capsLock; key: Qt.Key_CapsLock }

    MouseArea {
        anchors.fill: parent
        hoverEnabled: true
        onPositionChanged: root.greeter.activateWindow(root.Window.window)
        onClicked: panel.start()
    }
    SignIn {
        id: panel
        anchors.fill: parent
        focus: true
        userName: root.user ? root.user.realName || root.user.name : ""
        userIcon: root.user ? root.user.icon : ""
        needsPassword: !root.user || root.user.needsPassword
        askName: root.typeName
        capsLock: capsLock.locked
        actionLabel: "Log in"
        controller: false
        onPasswordChanged: root.greeter.userListPassword = password // keeps the screen on while typing
        onSubmitted: root.submit()
        rows: [
            SignInRow {
                icon: "system-users-symbolic"
                label: "Someone else"
                shown: people.count > 0
                onTriggered: {
                    // Goes through everyone, then offers to type a name.
                    if (root.typeName) {
                        root.typeName = false
                        root.greeter.userListIndex = 0
                    } else if (root.greeter.userListIndex + 1 < people.count) {
                        root.greeter.userListIndex++
                    } else {
                        root.typeName = true
                    }
                    panel.clear()
                    panel.message = ""
                }
            },
            SignInRow {
                icon: "video-display-symbolic"
                label: "Opens"
                value: sessions.count > root.greeter.sessionIndex ? sessions.objectAt(root.greeter.sessionIndex).display : ""
                shown: sessions.count > 1
                onTriggered: root.greeter.sessionIndex = (root.greeter.sessionIndex + 1) % sessions.count
            },
            SignInRow { icon: "system-suspend-symbolic"; label: "Sleep"; shown: PlasmaLogin.SessionManagement.canSuspend; onTriggered: PlasmaLogin.SessionManagement.suspend() },
            SignInRow { icon: "system-reboot-symbolic"; label: "Restart"; shown: PlasmaLogin.SessionManagement.canReboot; onTriggered: PlasmaLogin.SessionManagement.requestReboot(PlasmaLogin.SessionManagement.ConfirmationMode.Skip) },
            SignInRow { icon: "system-shutdown-symbolic"; label: "Shut down"; shown: PlasmaLogin.SessionManagement.canShutdown; onTriggered: PlasmaLogin.SessionManagement.requestShutdown(PlasmaLogin.SessionManagement.ConfirmationMode.Skip) }
        ]
    }
}
