#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Change Bazzite's installer so it installs our system. The drive and partition screens are left alone.

Usage: prepare.py INSTALLER_FOLDER (the "installer" folder from Bazzite's repository)
Stops if Bazzite's files aren't what we expect, so a half-changed installer is never built.
"""
import pathlib
import re
import shutil
import sys

root = pathlib.Path(sys.argv[1])
here = pathlib.Path(__file__).resolve().parent


def change(name, *edits):
    path = root / name
    text = path.read_text()
    for old, new in edits:
        if old not in text:
            sys.exit(f"{name}: can't find {old!r}. Bazzite changed its installer.")
        text = text.replace(old, new)
    path.write_text(text)


# Install our system. Bazzite looks for an image with "bazzite" in its name.
hook = root / "titanoboa_hook_postrootfs.sh"
text, count = re.subn(
    r'^imageref="\$\(podman images.*?^imagetag=[^\n]*\n',
    'imageref="${INSTALL_IMAGE_PAYLOAD%:*}"\nimagetag="${INSTALL_IMAGE_PAYLOAD##*:}"\n',
    hook.read_text(), flags=re.M | re.S)
if count != 1:
    sys.exit("titanoboa_hook_postrootfs.sh: can't find where the system to install is chosen.")
hook.write_text(text)

# No optional apps
(root / "kde_flatpaks/flatpaks").write_text("")
change("build.sh", ("xargs -r flatpak install", "mkdir -p /var/lib/flatpak\nxargs -r flatpak install"))

# Its name and look
change("iso.yaml", ("Bazzite-Live", "Vivid-Live"), ("Launch Bazzite Installer", "Install Vivid"))
change("system_files/shared/usr/bin/bootloader_restore", ("Bazzite", "Vivid"))
change("system_files/shared/usr/share/applications/bazzite_bootloader_restoring_tool.desktop", ("Bazzite", "Vivid"))
change("titanoboa_hook_postrootfs.sh", ('echo "Bazzite release', 'echo "Vivid release'))
overrides = root / "system_files/overrides"
vivid = here.parent / "image/vivid"
icons = overrides / "usr/share/icons/hicolor"
for icon in icons.glob("*/apps/org.fedoraproject.AnacondaInstaller.svg"):
    shutil.copy(vivid / "vivid.svg", icon)
(icons / "scalable/places").mkdir(parents=True, exist_ok=True)
shutil.copy(vivid / "vivid.svg", icons / "scalable/places/vivid.svg")
shutil.copy(vivid / "vivid.png", overrides / "usr/share/cockpit/branding/fedora/logo.png")
shutil.copy(vivid / "watermark.png", root / "watermark.png")

# The account files and home folder get wrong security labels too, which keeps rpm-ostree from starting.
change("system_files/shared/usr/share/anaconda/post-scripts/restore-selinux-labels.ks",
       ("restorecon -R /etc/selinux\n",
        "restorecon -R /etc/selinux\n\n# Account files and home folders\nrestorecon -RF /etc /var/home /var/lib/authselect || true\n"))

# Our welcome page instead of a desktop. Bazzite's own checks (old BIOS mode, too little memory, another Linux on the
# computer) still run before it.
shutil.copytree(here / "files", overrides, dirs_exist_ok=True)
change("system_files/shared/usr/bin/on_gui_login.sh",
       ("conky -c /usr/share/conky/conky.conf &\n", ""),
       ("\n    welcome_dialog\nfi", "\n    exec /usr/bin/vivid-welcome\nfi"),
       ("Bazzite", "Vivid"))
(root / "system_files/shared/etc/skel/.config/autostart/on_gui_login.desktop").unlink()

with (root / "titanoboa_hook_preinitramfs.sh").open("a") as file:
    file.write("\n# The start-up logo is packed in the next step.\n"
               "test -f /usr/share/plymouth/themes/spinner/watermark.png\n"
               "cp /src/watermark.png /usr/share/plymouth/themes/spinner/watermark.png\n")
with hook.open("a") as file:
    file.write(r"""
dnf install -qy python3-gobject gtk3
python3 -c 'import gi; gi.require_version("Gtk", "3.0"); gi.require_version("GdkPixbuf", "2.0")'
sed -i 's/^\(PRETTY_\)\?NAME=.*/\1NAME="Vivid"/' /usr/lib/os-release
rm -f /etc/skel/.config/autostart/bazzite-portal.desktop /etc/xdg/autostart/bazzite-announcement.desktop
# Our page is started in the desktop program's place, so that has to exist.
grep -q '^BusName=org.kde.plasmashell' /usr/lib/systemd/user/plasma-plasmashell.service
""")
