// SPDX-License-Identifier: GPL-2.0-or-later
// Lock screen in the side menu's style. KDE's lock program does the locking and checks the password.
// If this file can't load, that program shows its own plain unlock page instead.
import QtQuick
import org.kde.plasma.private.keyboardindicator as KeyboardIndicator
import org.kde.plasma.private.sessions
import org.consolesession.ui

Item {
    id: root

    property string notification // KDE sets this
    property string pendingPassword
    property bool waiting: false // KDE is ready for a password
    property bool answered: false // KDE is checking a password

    function answer(password) {
        waiting = false
        answered = true
        authenticator.respond(password)
    }

    function submit() {
        if (authenticator.unlocked) {
            Qt.quit()
            return
        }
        panel.message = ""
        panel.busy = true
        if (waiting) {
            answer(panel.password)
        } else {
            pendingPassword = panel.password
            authenticator.startAuthenticating()
        }
        panel.clear()
    }

    Component.onCompleted: {
        panel.start()
        authenticator.startAuthenticating()
    }

    Connections {
        target: authenticator
        function onFailed(kind) {
            if (kind != 0) // a fingerprint reader or similar, not the password
                return
            root.waiting = false
            retry.restart()
            // KDE also says "failed" when asked again too soon. Then nothing was checked, so keep what's typed.
            if (!root.answered)
                return
            root.answered = false
            panel.busy = false
            panel.message = "Wrong password. Try again."
            panel.rejected()
        }
        function onSucceeded() { Qt.quit() }
        function onInfoMessageChanged() { if (authenticator.infoMessage) panel.message = authenticator.infoMessage }
        function onErrorMessageChanged() { if (authenticator.errorMessage) panel.message = authenticator.errorMessage }
        function onPromptForSecretChanged() {
            if (authenticator.promptForSecret.length === 0)
                return
            if (root.pendingPassword.length > 0) {
                const password = root.pendingPassword
                root.pendingPassword = ""
                Qt.callLater(() => root.answer(password))
            } else {
                root.waiting = true
            }
        }
    }
    Timer { id: retry; interval: 1000; onTriggered: authenticator.startAuthenticating() }

    KeyboardIndicator.KeyState { id: capsLock; key: Qt.Key_CapsLock }
    SessionManagement { id: session }

    Rectangle { anchors.fill: parent; color: "#66000000" }
    MouseArea { anchors.fill: parent; onClicked: panel.start() }
    SignIn {
        id: panel
        anchors.fill: parent
        focus: true
        userName: kscreenlocker_userName
        userIcon: kscreenlocker_userImage
        capsLock: capsLock.locked
        actionLabel: "Unlock"
        onSubmitted: root.submit()
        rows: [
            SignInRow { icon: "system-suspend-symbolic"; label: "Sleep"; shown: session.canSuspend; onTriggered: session.suspend() }
        ]
    }
}
