#!/usr/bin/bash
# Runs inside the installer, on the virtual computer. Installs onto the blank drive with the same steps the real
# installer uses. Only the questions a person would answer are filled in here.
exec >/dev/ttyS0 2>&1
set -x
until systemctl is-active -q graphical.target; do sleep 2; done
sleep 60
echo "TEST: ready"
sleep 20
lsblk -o NAME,SIZE,SERIAL,FSTYPE
target=$(lsblk -dnro NAME,SERIAL | awk '$2=="target"{print $1}')
[ -n "$target" ] || { echo "TEST: failed, no target drive"; poweroff; }
{
    # Secure Boot isn't on here, and its two steps wait for a person.
    grep -v 'post-scripts/secureboot-' /usr/share/anaconda/interactive-defaults.ks
    cat <<KS
lang en_GB.UTF-8
keyboard gb
timezone Europe/London --utc
ignoredisk --only-use=$target
clearpart --all --initlabel --drives=$target
autopart --type=btrfs
rootpw --lock
user --name=tester --password=tester --plaintext --groups=wheel
KS
} >/tmp/test.ks
cat /tmp/test.ks
# Run from a USB stick, the installer only ever reads this file.
cp /tmp/test.ks /usr/share/anaconda/interactive-defaults.ks
user=$(id -u liveuser)
export PKEXEC_UID=$user XDG_RUNTIME_DIR=/run/user/$user DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$user/bus WAYLAND_DISPLAY=/run/user/$user/wayland-0
# "b" means begin. It's ignored until the drive scan is done, and closes the installer at the end.
(while sleep 20; do echo b; done) | timeout 2400 script -qefc "anaconda --liveinst --text" /dev/null
code=${PIPESTATUS[1]}
echo "anaconda finished: $code"
[ $code = 0 ] || for log in /tmp/anaconda.log /tmp/program.log /tmp/storage.log /tmp/anacoda_custom_logs/*; do echo "=== $log"; tail -n 60 "$log"; done
[ $code = 0 ] && echo "TEST: installed" || echo "TEST: failed to install"
sync
poweroff
