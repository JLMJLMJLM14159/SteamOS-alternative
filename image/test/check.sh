#!/usr/bin/bash
# Runs inside the new system, on the virtual computer.
exec >/dev/ttyS0 2>&1
for _ in $(seq 120); do
    systemctl is-active -q graphical.target && pgrep -f 'console-login-greeter|plasma-login-greeter' && break
    sleep 2
done
sleep 15
systemctl is-active graphical.target
pgrep -af 'login-greeter' || { echo "TEST: no login page"; journalctl -b --no-pager -p warning | tail -n 80; poweroff; }
systemctl --failed --no-pager
grep -E '^(NAME|PRETTY_NAME|ID)=' /etc/os-release; hostname
ls -l /boot/grub2/custom.cfg
echo "TEST: started"
sleep 20
[ -e /var/lib/second ] && poweroff || { touch /var/lib/second; systemctl reboot; }
