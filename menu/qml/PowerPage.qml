// SPDX-License-Identifier: GPL-2.0-or-later
import QtQuick

Page {
    id: root
    required property var confirm
    readonly property string warning: "Open apps will be asked to close. Anything you haven't saved may be lost."
    locked: confirm.visible
    onBack: menu.page = "menu"

    PageTitle { text: "Power" }
    LinkRow { label: "Sleep"; icon: "system-suspend-symbolic"; onActivated: { menu.close(); system.sleep() } }
    LinkRow {
        label: "Hibernate"
        icon: "system-hibernate-symbolic"
        enabled: system.canHibernate
        note: enabled ? "" : "Not set up"
        onActivated: { menu.close(); system.hibernate() }
    }
    LinkRow { id: restart; label: "Restart"; icon: "system-reboot-symbolic"; onActivated: root.confirm.ask(restart, "Restart?", root.warning, "Restart", () => { menu.close(false); system.restart() }) }
    LinkRow { id: off; label: "Shut down"; icon: "system-shutdown-symbolic"; onActivated: root.confirm.ask(off, "Shut down?", root.warning, "Shut down", () => { menu.close(false); system.shutDown() }) }
    LinkRow { id: out; label: "Log out"; icon: "system-log-out-symbolic"; onActivated: root.confirm.ask(out, "Log out?", root.warning, "Log out", () => { menu.close(false); system.logOut() }) }
}
