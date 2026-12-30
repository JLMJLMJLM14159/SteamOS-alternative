#!/usr/bin/python3 -I
# SPDX-License-Identifier: GPL-2.0-or-later
"""Put our page into the source of KDE's login program. Usage: patch-source.py SOURCE_FOLDER

Also makes the program stop when a page can't load, so console-login can open the normal one.
"""
import sys
from pathlib import Path

greeter = Path(sys.argv[1]) / "src/frontend/greeter"
here = Path(__file__).resolve().parent
main = greeter / "main.cpp"
page = greeter / "qml/Main.qml"
text = main.read_text("utf-8")
show = "        window->show();\n"
include = "#include <QCommandLineOption>\n"

ON_KEY = "Qt.callLater(() => PlasmaLogin.GreeterState.activateWindow(root.Window.window))"
if '"GreeterEventFilter"' in text:  # KDE 6.8 and later
    events = f"""PlasmaLogin.GreeterEventFilter {{
        window: root.Window.window
        onKeyPressed: {ON_KEY}
    }}"""
elif 'QStringLiteral("greeterEventFilter")' in text:  # KDE 6.7
    events = f"""Connections {{
        target: greeterEventFilter
        function onKeyPressed() {{ {ON_KEY} }}
    }}"""
else:
    events = None

if events is None or text.count(show) != 1 or text.count(include) != 1 or not page.is_file():
    sys.exit("KDE's login program has changed; nothing was changed")

ours = (here / "Main.qml").read_text("utf-8")
marker = next(line for line in ours.splitlines() if "//@EVENTS@" in line)
main.write_text(
    text.replace(include, include + "#include <QQuickItem>\n#include <cstdio>\n#include <cstdlib>\n").replace(
        show,
        """        if (!window->rootObject()) {
            fprintf(stderr, "The login page can't load\\n");
            _Exit(3);
        }
""" + show,
    ),
    "utf-8",
)
page.write_text(ours.replace(marker, "    " + events), "utf-8")
