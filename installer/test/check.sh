#!/usr/bin/bash
# Runs inside the installed system, on the virtual computer.
exec >/dev/ttyS0 2>&1
echo "TEST: start number $(journalctl --list-boots --no-pager | wc -l)"
echo "=== end of the previous start"; journalctl -b -1 --no-pager -o short-monotonic 2>/dev/null | tail -n 70
# Are files labelled wrongly for SELinux, and does fixing that let the update service start?
labels() {
    getenforce; ls -ldZ / /etc /etc/.pwd.lock /etc/passwd /etc/shadow /etc/group /var /var/home /run/systemd
    echo "wrong labels:"; restorecon -Rnv /etc /var/lib /var/home 2>&1 | head -n 60
    journalctl -b --no-pager -o cat -g 'avc: *denied' | sort | uniq -c | head -n 30
}
(echo "=== labels"; labels; sleep 25
echo "=== before"; systemctl reset-failed rpm-ostreed; systemctl start rpm-ostreed; systemctl is-active rpm-ostreed
restorecon -v /etc/.pwd.lock; systemctl reset-failed rpm-ostreed; systemctl start rpm-ostreed; echo "=== after fixing the lock file: $(systemctl is-active rpm-ostreed)"
restorecon -RF /etc; systemctl reset-failed rpm-ostreed; systemctl start rpm-ostreed; echo "=== after fixing all of /etc: $(systemctl is-active rpm-ostreed)"; labels) &
# Everything that looks wrong, and all of the health check's messages, as they happen
(journalctl -b -f -n all --no-pager -o short-monotonic -p warning &
journalctl -b -f -n all --no-pager -o short-monotonic -u 'greenboot*' -u plasmalogin -u 'bazzite-hardware-setup' -u systemd-logind &)
until systemctl is-active -q graphical.target; do sleep 2; done
sleep 45
echo "TEST: ready"
bootc status
rpm-ostree status
df -h / /var /boot
systemctl --failed --no-pager
journalctl -b --no-pager -u plasmalogin | tail -n 40
for _ in $(seq 90); do user=$(pgrep -u tester -x plasmashell) && break; sleep 2; done
if [ -z "$user" ]; then echo "TEST: failed to log in"; journalctl -b --no-pager -p warning | tail -n 120; else
    sleep 25
    echo "TEST: logged in"
    ps -u tester -o args= | grep -E 'console-|plasmashell|kwin_wayland' | grep -v grep
    run() { runuser -u tester -- env XDG_RUNTIME_DIR=/run/user/$(id -u tester) DBUS_SESSION_BUS_ADDRESS=unix:path=/run/user/$(id -u tester)/bus "$@"; }
    run systemctl --user --failed --no-pager
    run systemctl --user status console-menu.service --no-pager | head -n 30
    run journalctl --user -b --no-pager -u console-menu -u plasma-plasmashell | tail -n 60
fi
grep -E '^(NAME|ID|DEFAULT_HOSTNAME)=' /etc/os-release; hostname
ls /usr/share/wayland-sessions; ls -l /boot/grub2; cat /boot/grub2/custom.cfg; cat /boot/loader/entries/*.conf
[ -n "$user" ] && cat /home/tester/.config/kwinrc
echo "TEST: checked"
sleep 12
[ -n "$user" ] && run busctl --user call org.consolesession.Menu /Menu org.consolesession.Menu Open s apps
sleep 4
echo "TEST: apps page"
sleep 40
poweroff
