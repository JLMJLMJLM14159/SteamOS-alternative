// SPDX-License-Identifier: GPL-2.0-or-later
// "Shut down?" screen in the side menu's style. KDE's program shows it and does the work.
import QtQuick
import org.kde.plasma.private.sessions
import org.consolesession.ui

Item {
    id: root

    width: screenGeometry.width
    height: screenGeometry.height

    signal logoutRequested()
    signal haltRequested()
    signal haltUpdateRequested()
    signal suspendRequested(int spdMethod)
    signal rebootRequested()
    signal rebootRequested2(int opt)
    signal rebootUpdateRequested()
    signal cancelRequested()
    signal lockScreenRequested()
    signal cancelSoftwareUpdateRequested()

    readonly property real unit: Style.unitFor(width, height)
    readonly property bool everything: sdtype === ShutdownType.ShutdownTypeDefault
    readonly property bool restarting: sdtype === ShutdownType.ShutdownTypeReboot
    readonly property bool halting: sdtype === ShutdownType.ShutdownTypeHalt
    readonly property bool leaving: sdtype === ShutdownType.ShutdownTypeNone
    readonly property bool updates: softwareUpdatePending
    property int remaining: 30
    property bool counting: !everything

    function finish() {
        if (restarting)
            updates ? rebootUpdateRequested() : rebootRequested()
        else if (halting)
            updates ? haltUpdateRequested() : haltRequested()
        else
            logoutRequested()
    }
    Timer {
        running: root.counting
        interval: 1000
        repeat: true
        onTriggered: if (--root.remaining <= 0) { stop(); root.finish() }
    }

    Rectangle { anchors.fill: parent; color: "#aa000000" }
    MouseArea { anchors.fill: parent; onClicked: root.cancelRequested() }

    Rectangle {
        anchors.centerIn: parent
        width: 480 * root.unit
        height: body.implicitHeight + 48 * root.unit
        radius: 14 * root.unit
        color: Style.dialog
        MouseArea { anchors.fill: parent }

        FocusScope {
            id: scope
            anchors { fill: parent; margins: 24 * root.unit }
            focus: true
            Keys.onEscapePressed: root.cancelRequested()
            Keys.onBackPressed: root.cancelRequested()

            component Choice: ActionRow { width: body.width; unit: root.unit; height: 42 * root.unit }
            Column {
                id: body
                width: parent.width
                spacing: 4 * root.unit
                Words { unit: root.unit; size: 25; font.bold: true; text: root.everything ? "Power" : root.restarting ? "Restart?" : root.halting ? "Shut down?" : "Log out?" }
                Words {
                    width: parent.width
                    unit: root.unit; size: 16
                    color: Style.soft
                    wrapMode: Text.Wrap
                    bottomPadding: 12 * root.unit
                    text: "Anything you haven't saved may be lost."
                        + (otherPeople.count > 0 ? " Someone else is logged in too, and could lose work." : "")
                        + (rebootToFirmwareSetup ? " It will restart into the BIOS." : "")
                        + (root.counting ? " This happens by itself in " + root.remaining + " seconds." : "")
                }
                Choice { focus: true; icon: "dialog-cancel-symbolic"; label: "Cancel"; onActiveFocusChanged: if (!activeFocus) root.counting = false /* you're choosing, so stop the clock */; onPressed: root.cancelRequested() }
                Choice { visible: root.everything && spdMethods.SuspendState; icon: "system-suspend-symbolic"; label: "Sleep"; onPressed: root.suspendRequested(2) }
                Choice { visible: root.everything && spdMethods.HibernateState; icon: "system-hibernate-symbolic"; label: "Hibernate"; onPressed: root.suspendRequested(4) }
                Choice { visible: maysd && root.updates && (root.everything || root.restarting); icon: "system-reboot-symbolic"; label: "Install updates and restart"; onPressed: root.rebootUpdateRequested() }
                Choice { visible: maysd && (root.everything || root.restarting); icon: "system-reboot-symbolic"; label: "Restart"; onPressed: root.rebootRequested() }
                Choice { visible: maysd && root.updates && (root.everything || root.halting); icon: "system-shutdown-symbolic"; label: "Install updates and shut down"; onPressed: root.haltUpdateRequested() }
                Choice { visible: maysd && (root.everything || root.halting); icon: "system-shutdown-symbolic"; label: "Shut down"; onPressed: root.haltRequested() }
                Choice { visible: canLogout && (root.everything || root.leaving); icon: "system-log-out-symbolic"; label: "Log out"; onPressed: root.logoutRequested() }
            }
        }
    }
    SessionsModel { id: otherPeople; includeUnusedSessions: false; includeOwnSession: false }
}
