#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Change Bazzite's installer so it installs our system. The drive and partition screens are left alone.

Usage: prepare.py INSTALLER_FOLDER (the "installer" folder from Bazzite's repository)
Stops if Bazzite's files aren't what we expect, so a half-changed installer is never built.
"""
import pathlib
import re
import sys

root = pathlib.Path(sys.argv[1])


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

change("iso.yaml", ("Bazzite-Live", "Console-Live"), ("Launch Bazzite Installer", "Start the installer"))
change("system_files/shared/usr/bin/on_gui_login.sh",
       ("Welcome to the Live ISO for Bazzite\\\\!", "Welcome\\\\!"),
       ('install_button="Install Bazzite"', 'install_button="Install"'))

# Bazzite's own welcome window and announcements cover the installer's welcome box.
with hook.open("a") as file:
    file.write("\nrm -f /etc/skel/.config/autostart/bazzite-portal.desktop /etc/xdg/autostart/bazzite-announcement.desktop\n")
