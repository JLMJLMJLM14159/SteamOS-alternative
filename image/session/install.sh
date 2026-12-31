#!/bin/sh
# Windows get a bar with only an X. Usage: install.sh BIGSCREEN_ENV_FILE
# Stops with an error if Bigscreen no longer starts the way we expect.
set -eu
here=$(dirname "$(readlink -f "$0")")
install -Dm755 "$here/console-defaults" /usr/libexec/console-defaults
apply='^QT_QPA_PLATFORM=offscreen plasma-bigscreen-envmanager --apply-settings$'
test "$(grep -c "$apply" "$1")" -eq 1 || { echo "Bigscreen no longer applies its settings in $1" >&2; exit 1; }
grep -q '^/usr/libexec/console-defaults' "$1" || sed -i "s|$apply|/usr/libexec/console-defaults \|\| true\n&|" "$1"

kwin() { kwriteconfig6 --file /etc/xdg/kwinrc --group "$1" --key "$2" "$3"; }
kwin org.kde.kdecoration2 ButtonsOnLeft ""
kwin org.kde.kdecoration2 ButtonsOnRight X
kwin Windows TitlebarDoubleClickCommand Nothing
# Middle and right clicks on the bar would lower the window or offer to minimise it.
for state in Active Inactive; do for button in 2 3; do kwin MouseBindings "Command${state}Titlebar$button" Nothing; done; done

# Bigscreen blocks moving windows, but pop-ups and small videos need it. [$i] stops it from changing this back.
grep -q '^InteractiveWindowMoveEnabled' /etc/xdg/kwinrc || printf '\n[Windows]\nInteractiveWindowMoveEnabled[$i]=true\n' >> /etc/xdg/kwinrc

# Apps stay full size, even when their own title bar has a button to shrink them
install -Dm644 "$here/kwinrulesrc" /etc/xdg/kwinrulesrc

# Dragging a browser tab moves its window past that rule, so a small script puts it back
test -d /usr/share/kwin-wayland/scripts || { echo "KWin's scripts have moved" >&2; exit 1; }
for file in metadata.json contents/code/main.js; do
    install -Dm644 "$here/keep-full-size/$file" "/usr/share/kwin-wayland/scripts/vivid-keep-full-size/$file"
done
