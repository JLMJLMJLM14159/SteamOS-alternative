#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""Make Bigscreen hand the Home button to our side menu.

Usage: apply.py FOLDER   (the homescreen package's contents/ui folder)

Bigscreen keeps its own menu as a fallback: it opens whenever ours isn't running.
Stops without changing anything if Bigscreen's files no longer look as expected.
"""
import re
import sys
from pathlib import Path

HELPER = """
    // console-session: use our side menu when it is running
    DBus.DBusServiceWatcher {
        id: sideMenuWatcher
        busType: DBus.BusType.Session
        watchedService: "org.consolesession.Menu"
    }
    function callSideMenu(): bool {
        if (sideMenuWatcher.registered) {
            DBus.SessionBus.asyncCall({
                "service": "org.consolesession.Menu",
                "path": "/Menu",
                "iface": "org.consolesession.Menu",
                "member": "Home"
            });
        }
        return sideMenuWatcher.registered;
    }

"""


def guard(indent, call):
    return f"{indent}if ({call}) {{\n{indent}    return;\n{indent}}}\n"


IN_FUNCTION, IN_CONNECTION = " " * 8, " " * 12

# file -> list of (line, or pattern for one, that must appear exactly once, text added before it, text added after it)
CHANGES = {
    "main.qml": [
        ("import org.kde.plasma.plasmoid\n", "", "import org.kde.plasma.workspace.dbus as DBus\n"),
        ("    function activateHome() {\n", HELPER, guard(IN_FUNCTION, "root.callSideMenu()")),
        (re.compile(r"^    \w+\.BackHandler\.onActivated: \{\n", re.M), "", guard(IN_FUNCTION, "root.callSideMenu()")),
        ("        function onOpenTasksRequested() {\n", "", guard(IN_CONNECTION, "root.callSideMenu()")),
        ("        function onOpenHomeOverlayRequested() {\n", "", guard(IN_CONNECTION, "root.callSideMenu()")),
        ("        id: homeOverlayWindow\n", "", "        openSideMenu: () => root.callSideMenu()\n"),
    ],
    "homeoverlay/HomeOverlayWindow.qml": [
        ("    id: window\n", "", "    property var openSideMenu: () => false\n"),
        ("        function onToggleHomeOverlay() {\n", "", guard(IN_CONNECTION, "window.openSideMenu()")),
    ],
}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    results = {}
    for name, edits in CHANGES.items():
        text = (folder / name).read_text("utf-8")
        if "callSideMenu" in text or "openSideMenu" in text:
            sys.exit(f"{name} is already changed; nothing done")
        for line, before, after in edits:
            found = re.findall(line, text) if isinstance(line, re.Pattern) else [line] * text.count(line)
            if len(found) != 1:
                sys.exit(f"Bigscreen has changed: {name} should have exactly one\n{line}\nNothing was changed.")
            text = text.replace(found[0], before + found[0] + after)
        results[name] = text
    for name, text in results.items():
        (folder / name).write_text(text, "utf-8")
    print("Bigscreen now uses the side menu.")


main()
