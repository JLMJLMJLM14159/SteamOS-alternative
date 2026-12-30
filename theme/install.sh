#!/bin/sh
# Put our screens and colours over Bigscreen's. Usage: install.sh QT_QML_FOLDER
# Stops with an error if Bigscreen no longer keeps its screens where we expect them.
set -eu
here=$(dirname "$(readlink -f "$0")")
share=/usr/share
look=$share/plasma/look-and-feel/org.kde.plasma.bigscreen/contents
shell=$share/plasma/shells/org.kde.plasma.bigscreen/contents

for file in "$look/splash/Splash.qml" "$look/defaults" "$shell/lockscreen/LockScreen.qml"; do
    test -f "$file" || { echo "Missing: $file" >&2; exit 1; }
done
grep -q '^ColorScheme=' "$look/defaults" || { echo "Bigscreen no longer sets its colours in $look/defaults" >&2; exit 1; }

mkdir -p "$1/org/consolesession/ui" "$look/logout" "$shell/logout" "$share/color-schemes"
install -m644 "$here"/ui/* "$1/org/consolesession/ui/"
install -m644 "$here/SideMenu.colors" "$share/color-schemes/SideMenu.colors"
sed -i 's/^ColorScheme=.*/ColorScheme=SideMenu/' "$look/defaults"
install -m644 "$here/splash/Splash.qml" "$look/splash/Splash.qml"
install -m644 "$here/lockscreen/LockScreen.qml" "$shell/lockscreen/LockScreen.qml"
# KDE 6.7 looks for this in the first folder, later versions in the second.
install -m644 "$here/logout/Logout.qml" "$look/logout/Logout.qml"
install -m644 "$here/logout/Logout.qml" "$shell/logout/Logout.qml"
