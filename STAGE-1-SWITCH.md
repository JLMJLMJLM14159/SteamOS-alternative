# Stage 1: Switch Bazzite to our version

Do [Stage 0](STAGE-0-INSTALL.md) first. Your Mint drive isn't touched here either: these commands only
change the Bazzite system on the external SSD.

## 1. Check that GitHub built it

1. Open the repository's **Actions** tab. The newest **Build image** run needs a green tick. The first one
   can take an hour. If it has a red cross, open it, copy the last 50 lines of the step that failed, and send them to me.
2. New packages may start out private. Go to your GitHub profile, then **Packages**, then **steamos-alternative**. If it says
   Private, choose **Package settings**, then **Change visibility**, then **Public**. It contains no personal files.

## 2. Switch

In Bazzite, open Konsole. This downloads our version next to the current one. Nothing changes until you restart,
and your files and apps stay.

```bash
sudo bootc switch ghcr.io/jlmjlmjlm14159/steamos-alternative:latest
```

```bash
systemctl reboot
```

You'll see our own login page. **Opens** should already say **Plasma Bigscreen**; if not, select it to change it. Use a
keyboard here, because controllers only work after you log in.

## 3. Try it

| Press | What it does |
|---|---|
| Controller Home, or the Windows key | Open or close the side menu |
| Home twice, or Alt+Tab | Next open app, in alphabetical order |
| Print Screen | Take a screenshot. It waits in the menu, in red, and isn't saved until you say so |
| Right stick | Move the mouse, with a stick click to click (already part of Bigscreen) |

Install Steam games and Minecraft packs as usual. They appear in the Library by themselves.

Please check these, because I couldn't test them without your laptop:

- [ ] The controller works on the home screen with Steam **closed**
- [ ] It still works there with Steam **open**
- [ ] Home opens our menu during a Steam game and during Minecraft, and Steam doesn't react as well
- [ ] Moving around the menu doesn't move anything in the game
- [ ] Minecraft shows its pause menu when the side menu opens
- [ ] A real Print Screen shows the right picture
- [ ] Battery, Wi-Fi and brightness show in the menu
- [ ] Discord turns red and shows a card when someone messages you
- [ ] Sleep and wake work
- [ ] Settings, then **Sleep & Lock**: turn off **Always stay awake**, and the screen turns off after the time you pick
- [ ] Settings, then **Updates & About**: **Update now** finishes, and the version is right
- [ ] Settings, then **Night Light**: the screen gets warmer
- [ ] The login page takes your password and opens Bigscreen
- [ ] The lock screen looks like the side menu and unlocks
- [ ] Settings and password prompts are dark like the menu

For anything that fails, save a log straight afterwards and send me the newest file in the **Side menu logs**
folder in your home folder:

```bash
console-log
```

If the menu crashes or freezes, this happens by itself: it restarts and shows a card with the log's name, or pressing
Home shows a message with a **Restart the menu** button. Your user name and computer name are taken out of the
log, but it can contain app names and controller names, so look through it before you send it.

## If something goes wrong

**The controller acts up on the home screen.** Turn off only the controller helper, then log out and in:

```bash
kwriteconfig6 --file console-sessionrc --group General --key ControllerHelper --type bool false
```

Turn it back on:

```bash
kwriteconfig6 --file console-sessionrc --group General --key ControllerHelper --type bool true
```

**The side menu misbehaves.** Save a log as above, then restart it:

```bash
systemctl --user restart console-menu
```

**The screen is unusable.** Log out, then change **Opens** to **Plasma** on the login page.

**The login page doesn't work.** If ours can't start or crashes, KDE's normal one opens by itself. If it's stuck instead, press
Ctrl+Alt+F3, log in there with your name and password, and run this to always use KDE's normal page. It changes one
setting in `/etc`:

```bash
sudo mkdir -p /etc/systemd/user/plasma-login.service.d && sudo ln -sf /dev/null /etc/systemd/user/plasma-login.service.d/console-login.conf
```

```bash
systemctl reboot
```

Undo that, to get ours back after a restart:

```bash
sudo rm /etc/systemd/user/plasma-login.service.d/console-login.conf
```

You can also restart and pick the previous version in the boot menu.

**Settings and prompts are still light.** This happens if you used Bigscreen before this version. Run this, then log out and in.
It only makes KDE load its theme again:

```bash
rm ~/.config/kdedefaults/package
```

## Undo

Go back to the version you had before:

```bash
sudo bootc rollback
```

Or return to normal Bazzite for good:

```bash
sudo bootc switch ghcr.io/ublue-os/bazzite:stable
```

Restart after either one. You can also pick the previous version in the boot menu if it won't start.

To delete the game shortcuts we made (only ours; your games stay), run this before you switch back:

```bash
console-library --remove
```
