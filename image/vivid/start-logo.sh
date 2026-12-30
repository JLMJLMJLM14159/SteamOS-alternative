#!/bin/sh
# Puts the Vivid logo on the start-up screen. That means repacking the small system the computer starts from, the same
# way Bazzite packs it. Stops with an error unless the result has exactly the same parts as before.
set -eu
here=$(dirname "$(readlink -f "$0")")
logo=/usr/share/plymouth/themes/spinner/watermark.png
test -f "$logo"
kernel=$(ls /usr/lib/modules)
start=/usr/lib/modules/$kernel/initramfs.img
test -f "$start" # also fails if there are two kernels
parts() { lsinitrd -m "$start" | sort; }
before=$(parts)
install -m644 "$here/watermark.png" "$logo"
DRACUT_NO_XATTR=1 dracut --no-hostonly --kver "$kernel" --reproducible --tmpdir /tmp --add fido2 --force "$start"
chmod 600 "$start"
[ "$(parts)" = "$before" ] || { echo "The start-up files have different parts than before:" >&2; echo "$before" > /tmp/before; parts | diff /tmp/before - >&2; exit 1; }
lsinitrd -f "${logo#/}" "$start" | cmp - "$logo"
echo "Start-up logo changed for kernel $kernel."
