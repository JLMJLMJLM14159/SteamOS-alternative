#!/bin/sh
# Removes parts of Bazzite that Vivid doesn't use. rpm refuses, and the build stops, if anything we keep needs one of them.
# Packages ending in -selinux only hold security rules, and removing them normally rewrites the system's rules. So they
# stay, except Waydroid's, which can't stay without Waydroid. It's removed without that step; its unused rule remains.
set -eu
share=/usr/share
rpm -qa --qf '%{NAME}\n' | sort -u > /tmp/packages
remove=$(grep -xE \
    -e 'waydroid' `# Android apps` \
    -e 'cockpit(-.*)?' `# manage the computer from a web browser` \
    -e 'krunner-yafti|bazzite-portal' `# the rest of the Portal` \
    -e 'plasma-oxygen|oxygen-icon-theme' `# an old KDE look` \
    -e 'krdc|krdc-libs|stress-ng|f3|webapp-manager|tailscale' \
    -e 'tesseract-langpack-(ces|chi_sim|chi_sim_vert|chi_tra|chi_tra_vert|deu|ell|fra|ita|jpn|jpn_vert|nld|pol|por|rus|spa|tur)' \
    /tmp/packages | grep -v -- '-selinux$')
for name in waydroid cockpit-system krdc stress-ng f3 webapp-manager tailscale; do
    echo "$remove" | grep -qx -- "$name" || echo "Bazzite no longer has $name"
done
if rpm -q waydroid-selinux; then rpm -e --nodeps --noscripts waydroid-selinux; fi
# shellcheck disable=SC2086
rpm -e $remove
rm /tmp/packages

# Parts Bazzite adds itself, outside packages
rm -rf $share/applications/Waydroid $share/applications/waydroid-container-restart.desktop \
    /etc/default/waydroid-launcher /usr/bin/waydroid-launcher /usr/libexec/waydroid-* \
    $share/polkit-1/actions/org.bazzite.waydroid.policy $share/polkit-1/rules.d/30-waydroid.rules \
    $share/containers/systemd/cockpit-container.container /usr/lib/systemd/system/cockpit.service \
    $share/applications/bbrew.desktop /usr/bin/bbrew-helper $share/applications/bazzite-steam-bpm.desktop

# Homebrew. Anything already installed with it stays in /home/linuxbrew.
for unit in $(cd /usr/lib/systemd/system && ls | grep -E '^brew-.*\.(service|timer)$'); do
    systemctl disable "$unit" 2>/dev/null || true
    rm "/usr/lib/systemd/system/$unit"
done
rm -f $share/homebrew.tar.zst /etc/profile.d/brew*.sh $share/fish/vendor_conf.d/*brew*.fish
find /etc/systemd /usr/lib/systemd -xtype l \( -name 'brew-*' -o -name '*waydroid*' -o -name 'cockpit*' -o -name 'tailscale*' \) -delete

echo "Removed: $(echo $remove)"
echo "Still mentions Homebrew: $(find /etc /usr/lib/systemd /usr/lib/tmpfiles.d -name '*brew*' 2>/dev/null | tr '\n' ' ')"
echo "Apps left:"; ls $share/applications | tr '\n' ' '
