#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""Make Bigscreen hand the Home button to our side menu, and make the scroll wheel work on its home screen.

Usage: apply.py FOLDER   (the homescreen package's contents/ui folder)

Bigscreen's own menu no longer opens. If ours isn't working, SideMenuProblem.qml says so and has a log saved.
Stops without changing anything if Bigscreen's files no longer look as expected.
"""
import re
import shutil
import sys
from pathlib import Path

HELPER = """
    // console-session: our side menu replaces Bigscreen's
    DBus.DBusServiceWatcher {
        id: sideMenuWatcher
        busType: DBus.BusType.Session
        watchedService: "org.consolesession.Menu"
    }
    SideMenuProblem {
        id: sideMenuProblem
        running: sideMenuWatcher.registered
        onHomeRequested: tasksModel.minimizeAllTasks()
    }
    function openSideMenu() {
        sideMenuProblem.pressHome();
    }

"""


SCROLL = """    // console-session: scrolling moves between rows
    HomeScroll {
        anchors.fill: parent
        rows: launcher
    }

"""


def instead(indent, call):
    return f"{indent}{call};\n{indent}return;\n"


IN_FUNCTION, IN_CONNECTION = " " * 8, " " * 12

# file -> list of (line, or pattern for one, that must appear exactly once, text added before it, text added after it)
CHANGES = {
    "main.qml": [
        ("import org.kde.plasma.plasmoid\n", "", "import org.kde.plasma.workspace.dbus as DBus\n"),
        ("    function activateHome() {\n", HELPER, instead(IN_FUNCTION, "root.openSideMenu()")),
        (re.compile(r"^    \w+\.BackHandler\.onActivated: \{\n", re.M), "", instead(IN_FUNCTION, "root.openSideMenu()")),
        ("        function onOpenTasksRequested() {\n", "", instead(IN_CONNECTION, "root.openSideMenu()")),
        ("        function onOpenHomeOverlayRequested() {\n", "", instead(IN_CONNECTION, "root.openSideMenu()")),
        ("        id: homeOverlayWindow\n", "", "        openSideMenu: () => root.openSideMenu()\n"),
    ],
    "HomeScreen.qml": [
        ("    LauncherMenu {\n        id: launcher\n", SCROLL, ""),
    ],
    "homeoverlay/HomeOverlayWindow.qml": [
        ("    id: window\n", "", "    property var openSideMenu: () => {}\n"),
        ("        function onToggleHomeOverlay() {\n", "", instead(IN_CONNECTION, "window.openSideMenu()")),
    ],
}


def main():
    if len(sys.argv) != 2:
        sys.exit(__doc__)
    folder = Path(sys.argv[1])
    added = [Path(__file__).with_name(name) for name in ("SideMenuProblem.qml", "HomeScroll.qml")]
    for file in added:
        if not file.is_file():
            sys.exit(f"{file} is missing; nothing done")
    results = {}
    for name, edits in CHANGES.items():
        text = (folder / name).read_text("utf-8")
        if "openSideMenu" in text or "HomeScroll" in text:
            sys.exit(f"{name} is already changed; nothing done")
        for line, before, after in edits:
            found = re.findall(line, text) if isinstance(line, re.Pattern) else [line] * text.count(line)
            if len(found) != 1:
                sys.exit(f"Bigscreen has changed: {name} should have exactly one\n{line}\nNothing was changed.")
            text = text.replace(found[0], before + found[0] + after)
        results[name] = text
    for name, text in results.items():
        (folder / name).write_text(text, "utf-8")
    for file in added:
        shutil.copy(file, folder / file.name)
    print("Bigscreen now uses the side menu.")


main()
