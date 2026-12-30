#!/usr/bin/bash
# Runs inside the installer, on the virtual computer. vm.py clicks through the screens.
exec >/dev/ttyS0 2>&1
until systemctl is-active -q graphical.target; do sleep 2; done
until pgrep -u liveuser -f vivid-welcome; do sleep 2; done
sleep 20
echo "TEST: ready"
sleep infinity
