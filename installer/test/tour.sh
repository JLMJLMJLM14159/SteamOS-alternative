#!/usr/bin/bash
# Runs inside the installer, on the virtual computer. vm.py clicks through the screens.
exec >/dev/ttyS0 2>&1
until systemctl is-active -q graphical.target; do sleep 2; done
until shell=$(pgrep -u liveuser -x plasmashell | head -n 1) && [ -n "$shell" ]; do sleep 2; done
sleep 45
echo "TEST: ready"
sleep infinity
