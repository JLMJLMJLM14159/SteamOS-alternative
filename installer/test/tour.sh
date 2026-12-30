#!/usr/bin/bash
# Runs inside the installer, on the virtual computer. Opens the installer as the welcome window's button does.
exec >/dev/ttyS0 2>&1
until systemctl is-active -q graphical.target; do sleep 2; done
until shell=$(pgrep -u liveuser -x plasmashell | head -n 1) && [ -n "$shell" ]; do sleep 2; done
sleep 45
echo "TEST: ready"
sleep 10
pkill yad
mapfile -d '' -t settings < <(grep -zE '^(WAYLAND_DISPLAY|DISPLAY|XAUTHORITY|XDG_[A-Z_]*|DBUS_SESSION_BUS_ADDRESS|LANG|HOME|PATH|KDE_[A-Z_]*)=' "/proc/$shell/environ")
echo "TEST: opening"
runuser -u liveuser -- env "${settings[@]}" liveinst
sleep infinity
