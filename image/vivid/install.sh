#!/bin/sh
# Names the system Vivid, removes Bazzite's own apps and the normal desktop, and hides the boot menu.
# Stops with an error if the parts that matter aren't where we expect them.
# Not changed: ID=bazzite and file names, which updates and the installer rely on.
set -eu
here=$(dirname "$(readlink -f "$0")")
site=https://github.com/JLMJLMJLM14159/Vivid
share=/usr/share
places=$share/icons/hicolor/scalable/places

# Name
os=/usr/lib/os-release
grep -q '^NAME="Bazzite"$' "$os" && grep -q '^ID=bazzite$' "$os" || { echo "Unexpected $os" >&2; exit 1; }
sed -i -e 's/^\(PRETTY_\)\?NAME=.*/\1NAME="Vivid"/' \
    -e 's/^DEFAULT_HOSTNAME=.*/DEFAULT_HOSTNAME="vivid"/' \
    -e 's/^BOOTLOADER_NAME="Bazzite/BOOTLOADER_NAME="Vivid/' \
    -e 's/^LOGO=.*/LOGO=vivid/' \
    -e "s#^\(HOME\|DOCUMENTATION\|SUPPORT\)_URL=.*#\1_URL=\"$site\"#" \
    -e "s|^BUG_REPORT_URL=.*|BUG_REPORT_URL=\"$site/issues\"|" "$os"
sed -i 's/^Bazzite/Vivid/' /etc/system-release
install -Dm644 "$here/kcm-about-distrorc" /etc/xdg/kcm-about-distrorc

# Logos
install -Dm644 "$here/vivid.svg" "$places/vivid.svg"
for name in distributor-logo distributor-logo-white bazzite-logo bazzite-logo-le bazzite-logo-white; do
    install -m644 "$here/vivid.svg" "$places/$name.svg"
done
rm -f $share/icons/hicolor/*/bazzite-logo-icon.png $share/icons/hicolor/icon-theme.cache
install -Dm644 "$here/logo.txt" $share/ublue-os/bazzite/logo.txt

# Wallpaper. Bazzite's login page and other defaults all point at convergence.jxl.
papers=$share/wallpapers
test -f $papers/convergence.jxl
install -Dm644 "$here/wallpaper/vivid.jxl" $papers/Vivid/contents/images/3840x2160.jxl
install -m644 "$here/wallpaper/metadata.json" $papers/Vivid/metadata.json
install -m644 "$here/wallpaper/vivid.jxl" $papers/convergence.jxl
layout=$share/plasma/look-and-feel/org.kde.plasma.bigscreen/contents/layouts/org.kde.plasma.bigscreen-layout.js
grep -q '"SlidePaths", "/usr/share/wallpapers/"' $layout
sed -i -e 's/org\.kde\.slideshow/org.kde.image/g' -e '/SlideInterval/d' \
    -e 's#"SlidePaths", "/usr/share/wallpapers/"#"Image", "file:///usr/share/wallpapers/Vivid/"#' $layout
install -Dm644 "$here/wallpaper/vivid-wallpaper.js" \
    $share/plasma/shells/org.kde.plasma.bigscreen/contents/updates/vivid-wallpaper.js
printf '\n[Greeter][Wallpaper][org.kde.image][General]\nImage=file://%s/Vivid/\n' $papers >> /etc/xdg/kscreenlockerrc

# Our Wallpaper page in Settings replaces Bigscreen's, which opens the desktop's window for it
old=$(find /usr/lib64/qt6/plugins -name kcm_mediacenter_wallpaper.so)
test -n "$old" || { echo "Bigscreen's Wallpaper page has moved" >&2; exit 1; }
rm -f "$old" $share/applications/kcm_mediacenter_wallpaper.desktop

# Terminal welcome
motd=$share/ublue-os/motd
install -Dm644 "$here/welcome.md" $motd/template.md
install -Dm644 "$here/welcome.md" $motd/template.sv.md
rm -rf $motd/tips

# Portal, Documentation, Discourse and announcements
rm -f /etc/skel/.config/autostart/bazzite-portal.desktop /etc/xdg/autostart/bazzite-announcement.desktop \
    $share/applications/bazzite-documentation.desktop $share/applications/discourse.desktop \
    $share/applications/*yafti*.desktop /usr/lib64/qt6/plugins/kf6/krunner/*yafti*

# App store: no banners, and no advice to switch to another Bazzite
python3 -I "$here/app-store.py" $share/ublue-os/bazaar

# Only our look on the login page. The desktop's files stay, because Bigscreen uses many of them.
ls $share/wayland-sessions/*bigscreen*.desktop >/dev/null
find $share/wayland-sessions $share/xsessions -name '*.desktop' ! -name '*bigscreen*' -delete 2>/dev/null || true
rm -f $share/applications/plasma-bigscreen-swap-session.desktop

# Boot menu
install -Dm644 "$here/boot-menu.cfg" $share/vivid/boot-menu.cfg
install -Dm755 "$here/vivid-boot-menu" /usr/libexec/vivid-boot-menu
install -Dm644 "$here/vivid-boot-menu.service" /usr/lib/systemd/system/vivid-boot-menu.service
systemctl enable vivid-boot-menu.service

# Security labels the installer can leave wrong
test -x /usr/sbin/restorecon
install -Dm644 "$here/vivid-labels.service" /usr/lib/systemd/system/vivid-labels.service
install -Dm644 "$here/vivid-home-labels.service" /usr/lib/systemd/system/vivid-home-labels.service
systemctl enable vivid-labels.service vivid-home-labels.service

echo "Apps that still say Bazzite:"
grep -il '^\(Name\|GenericName\|Comment\)\(\[en[^]]*\]\)\?=.*bazzite' $share/applications/*.desktop || echo "(none)"
