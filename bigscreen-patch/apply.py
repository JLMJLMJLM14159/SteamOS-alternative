#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""Make Bigscreen hand the Home button to our side menu, open its options when an app is held or right-clicked, make the scroll wheel work on its home screen, and show
favourites and open apps there instead of long lists.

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


TYPING = """    // console-session: typing searches the apps
    Keys.onPressed: (event) => {
        if (event.text.length !== 1 || event.text < " " || event.text === "\\x7f"
            || event.modifiers & (Qt.ControlModifier | Qt.AltModifier | Qt.MetaModifier)) {
            return;
        }
        launcher.search(event.text);
        event.accepted = true;
    }

"""

SCROLL = """    // console-session: scrolling moves between rows
    HomeScroll {
        anchors.fill: parent
        rows: launcher
    }

"""


LINK = """
    // console-session: favourites and open apps, the same as in the side menu
    MenuLink {
        id: menuLink
        onFirstAdded: favAppsView.currentIndex = 0
    }

    // When every row fits on the screen, nothing has to scroll
    readonly property real rowsHeight: launcherHomeColumn.implicitHeight
    readonly property bool allFits: rowsHeight <= height - startY + 1

    function search(typed) {
        menuLink.search(typed);
    }
    function options(app) {
        menuLink.options(app);
    }
"""

OPEN_NOW = """        DelegateListView {
            id: openView
            property var currentViewUpwards: visible ? openView : root.navigationUp
            property var currentViewDownwards: visible ? openView : favAppsView.currentViewDownwards

            title: "Open now"
            opacity: root.sectionOpacity(openView)
            Behavior on opacity { OpacityAnimator { duration: Kirigami.Units.longDuration } }
            model: menuLink.openApps
            visible: count > 0
            currentIndex: 0
            onVisibleChanged: if (!visible && launcherHomeColumn.currentSection === openView)
                favAppsView.forceActiveFocus()
            onActiveFocusChanged: if (activeFocus)
                launcherHomeColumn.currentSection = openView
            delegate: Delegates.OpenAppDelegate {
                app: model
                onLongClick: menuLink.options(model.key)
                onClicked: {
                    Bigscreen.NavigationSoundEffects.playClickedSound();
                    menuLink.switchTo(model.key);
                }
            }

            navigationUp: root.navigationUp
            navigationDown: favAppsView.currentViewDownwards
        }

"""

SECTION = '    <entry name="show{}" type="Bool">\n        <default>{}</default>\n'


def instead(indent, call):
    return f"{indent}{call};\n{indent}return;\n"


IN_FUNCTION, IN_CONNECTION = " " * 8, " " * 12

# file -> list of (line, or pattern for one, that must appear exactly once, text added before it, text added after it)
# With None before it, the line is replaced.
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
        ("    HomeHeader {\n        id: header\n", TYPING, ""),
        ("    LauncherMenu {\n        id: launcher\n", SCROLL, ""),
        ("            const desiredY = parent.height / 2;\n", None,
         "            // Higher up if that makes every row fit\n"
         "            const highest = parent.height - launcher.rowsHeight;\n"
         "            const desiredY = highest >= minY ? Math.min(parent.height / 2, highest - Kirigami.Units.gridUnit * 1.5) : parent.height / 2;\n"),
    ],
    "launcher/LauncherMenu.qml": [
        ("        // TODO: show options\n", None, "        launcherHome.options(app.storageId);\n"),
        ("    readonly property bool scrolledDown: launcherHome.scrolledDown\n", "", "    readonly property real rowsHeight: launcherHome.rowsHeight\n\n    function search(typed) {\n        launcherHome.search(typed);\n    }\n"),
    ],
    "launcher/LauncherHome.qml": [
        ("    property Item navigationUp\n", "", LINK),
        ("    readonly property bool scrolledDown: launcherHomeColumn.currentSection && ", None,
         "    readonly property bool scrolledDown: !allFits && launcherHomeColumn.currentSection && "),
        ("        return section.y < current.y ? 0 : 0.5;\n", None, "        return section.y < current.y && !allFits ? 0 : 0.5;\n"),
        ("            if (!currentSection) {\n", None, "            if (!currentSection || root.allFits) {\n"),
        ("            title: i18n(\"Favorites\")\n", None, "            title: \"Favourites\"\n"),
        ("            model: Plasmoid.favsListModel\n", None, "            model: menuLink.favourites\n"),
        ("            property var currentViewUpwards: visible ? favAppsView : root.navigationUp\n", None,
         "            property var currentViewUpwards: visible ? favAppsView : openView.currentViewUpwards\n"),
        ("            navigationUp: root.navigationUp\n", None, "            navigationUp: openView.currentViewUpwards\n"),
        ("launcherHomeColumn.currentSection !== favAppsView.currentViewDownwards\n", None,
         "launcherHomeColumn.currentSection !== openView.currentViewDownwards\n"),
        ("        favAppsView.currentViewDownwards?.forceActiveFocus();\n", None, "        openView.currentViewDownwards?.forceActiveFocus();\n"),
        ("        readonly property Item firstSection: favAppsView.currentViewDownwards\n", None,
         "        readonly property Item firstSection: openView.currentViewDownwards\n"),
        # The first row. Added last, as it has some of the lines looked for above.
        ("        DelegateListView {\n            id: favAppsView\n", OPEN_NOW, ""),
    ],
    "launcher/delegates/IconDelegate.qml": [
        ("    Keys.onPressed: (event) => {\n        if (event.isAutoRepeat){\n            return;\n        }\n",
         "    // console-session: the same as holding\n"
         "    TapHandler {\n"
         "        acceptedButtons: Qt.RightButton\n"
         "        onTapped: {\n"
         "            if (delegate.listView && delegate.modelIndex >= 0) {\n"
         "                delegate.listView.forceActiveFocus();\n"
         "                delegate.listView.currentIndex = delegate.modelIndex;\n"
         "            }\n"
         "            delegate.longClick();\n"
         "        }\n"
         "    }\n\n",
         "        if (event.key == Qt.Key_Menu) {\n            event.accepted = true;\n            delegate.longClick();\n            return;\n        }\n"),
    ],
    "launcher/delegates/FavDelegate.qml": [
        # The "Add favourites" and "All apps" tiles
        ("    onClicked: {\n", "", "        if (modelData.action) {\n            modelData.action === \"add\" ? favsManagerWindowView.showOverlay() : menuLink.openAllApps();\n            return;\n        }\n"),
    ],
    # Off to start with. "Edit Home Screen" can bring them back.
    "../config/main.xml": [
        (SECTION.format(row, "true"), None, SECTION.format(row, "false")) for row in ("Recent", "Applications", "Games")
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
    added = {Path(__file__).with_name(name): folder / place / name for name, place in
             (("SideMenuProblem.qml", ""), ("HomeScroll.qml", ""), ("MenuLink.qml", "launcher"),
              ("OpenAppDelegate.qml", "launcher/delegates"))}
    for file in added:
        if not file.is_file():
            sys.exit(f"{file} is missing; nothing done")
    results = {}
    for name, edits in CHANGES.items():
        text = (folder / name).read_text("utf-8")
        if any(word in text for word in ("openSideMenu", "HomeScroll", "menuLink", "console-session")):
            sys.exit(f"{name} is already changed; nothing done")
        for line, before, after in edits:
            found = re.findall(line, text) if isinstance(line, re.Pattern) else [line] * text.count(line)
            if len(found) != 1:
                sys.exit(f"Bigscreen has changed: {name} should have exactly one\n{line}\nNothing was changed.")
            text = text.replace(found[0], after if before is None else before + found[0] + after)
        results[name] = text
    for name, text in results.items():
        (folder / name).write_text(text, "utf-8")
    for file, place in added.items():
        shutil.copy(file, place)
    print("Bigscreen now uses the side menu, its favourites and its open apps.")


main()
