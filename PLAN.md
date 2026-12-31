# Console session: design and staged plan

Status: built, and tested in the cloud. Next is the first laptop test: [Stage 0](STAGE-0-INSTALL.md), then
[Stage 1](STAGE-1-SWITCH.md).

| Folder | What it is |
|---|---|
| `menu/` | Side menu, notifications, app switching, controller helper |
| `library/` | Makes Apps entries for Steam games and Minecraft packs |
| `screenshot/` | Screenshot app |
| `settings/` | Our nine pages in Settings: Notifications, Sleep & Lock, Night Light, Startup Apps, Side Menu, Storage, Wallpaper, Updates & About, More Settings |
| `bigscreen-patch/` | Makes Bigscreen's Home button open our menu instead of its own, and the scroll wheel work on the home screen |
| `theme/` | Our login, lock, power and loading screens, and the colours for everything else |
| `log/` | Saves a log when the menu crashes or freezes |
| `image/` | The Vivid system, built by GitHub: `vivid/` is the name, logos and boot menu, `session/` the window bars |
| `installer/` | The installer USB stick. GitHub no longer builds it, because updates don't need it. To build one again, bring back `iso.yml` and `iso-test.yml` in `.github/workflows/` from the history |

## Goal

One session, for one person, where fullscreen games (mainly modded Minecraft, plus Steam)
and desktop apps such as Discord stay running together. A button switches between them.
Nothing closes.

**Must do**
- Work with controller, mouse and keyboard, or touch
- Show Steam games, non-Steam games and Minecraft packs in one library
- Open a side menu with one button: current game, open apps, home, library, settings, volume, brightness
  and power
- Sleep and resume, and work offline

**Won't do**
- Features for one particular app or game. The library may read launchers' game lists, but the interface treats
  every app the same
- Hiding launchers automatically, play sets, world backups or video clips
- Performance controls (FPS limit, overlay, scaling, power mode). Use each game's own settings. These can
  be added later, for example for a handheld
- Install optional apps automatically. Discord, Chrome, Minecraft launchers and similar are installed only
  when you choose them
- Use a separate desktop look. Bigscreen is the only interface, and normal apps such as Chrome open
  inside it. If something breaks, go back to the previous version
- Draw Discord on top of the game (you chose instant switching)
- Support other people's machines
- Copy Steam's interface
- Touch the laptop's internal drive

## Approach

**Picked:** Plasma Bigscreen on Bazzite's KDE desktop version, plus small add-ons.

- **Plain KDE** is simpler but less console-like. It is the fallback.
- **OpenGamepadUI** has more gaming features, but its full session is built around gamescope,
  which is risky on Iris Xe.

**Why Bazzite's KDE desktop version:** its docs list Intel support, Steam is included, and system
changes can be rolled back. The `deck` version is ruled out because its docs say non-Arc Intel GPUs
will not boot Gaming Mode.

## What Bigscreen already does

Read from its source code, not yet tested on hardware:

| Need | What exists |
|---|---|
| Switch apps during a game | The controller's **Home/Guide button** opens an overlay with running apps, even while a game uses the controller |
| Switch to a normal desktop | A "swap" command changes the interface without ending the session |
| Game library | Any app shortcut marked `Game` appears in a Games row |
| Controller navigation | Built in, and it turns itself off when another program uses the controller |

So we need to build three small things: a library script, a side menu, and possibly a
controller helper.

## Where Steam Input fits

- **In games:** use Steam Input for remapping, gyro and per-game layouts. Minecraft can use it too if
  the pack is launched through Steam.
- **Home screen, desktop and switching:** use Bigscreen, so these still work when Steam is closed.
- Only one of them should control the desktop at a time, or one press may count twice.

## Cloud test results (30 December 2026)

Real Bigscreen 6.7.5 on Ubuntu 26.10 with a virtual screen, a small game (Luanti) and a file manager.
Not tested: Bazzite, Steam, Minecraft, Discord, a physical controller, sleep or performance.

- App shortcuts marked `Game` appeared in the Games row.
- The controller service's Home signal opened the menu over the running game.
- 19 of 20 app switches worked. The first failed because the menu was already open from a cancelled run.
- Both apps kept running through every switch and a swap to the normal desktop.
- **Use Bigscreen 6.8 or newer.** In 6.7, the menu has no way to take the controller back from a game, so
  it could open but not respond. The 6.8 source adds this.

### Our own parts (30 December 2026)

Tested in real Bigscreen 6.7.5 on a virtual screen:

| Check | Result |
|---|---|
| Home opens the menu, and the app behind loses the focus and gets it back | 25 of 25 |
| Pressing Home twice switches app | 20 of 20 |
| Close is a normal request; a stubborn app stays open | Passed |
| Force quit stops the whole app and nothing else | Passed |
| Red rows, notification cards, sound page, music buttons, Library, Settings page | Passed |
| Screenshot: copy, save, not covering the game | Passed, with a stand-in picture |
| If the menu crashes or freezes, a message says so, a log is saved and it can be restarted | Passed, with a stand-in for the system's service manager |
| Alt+Tab goes back to the desktop, even after a crash | Passed |
| Settings pages work with only the keyboard, and save to KDE's own settings files | Passed, with stand-ins for Bazzite's updater and power service |
| Lock screen: wrong and empty passwords stay locked, the right one unlocks | Passed, with a real password check |
| Login page: wrong password, someone else, choosing what opens | Passed, in KDE's test mode |
| If our login page can't load or crashes, KDE's normal one opens; the same for the lock screen | Passed, with a stand-in for the normal login page |
| Power screen: every choice shows, the countdown stops when you move, Restart reaches KDE | Passed, with a stand-in for the system's power service |

Not tested: a real controller, Steam, Minecraft, Bazzite, sleep, battery, Wi-Fi and brightness, a real login through our page,
and the GitHub build.

Left as they are: the start-up logo before the login page (changing it means rebuilding the files Bazzite boots from),
and the insides of other people's apps.

## Main risks

1. **Steam may disable home-screen navigation.** Bigscreen ignores the controller whenever another
   program has it open. Steam may keep it open all the time.
   *Likely fix:* a helper that decides based on which window is in front. Bigscreen has a setting
   it can use.
2. **Steam may also react to the Home button.**
   *Likely fix:* turn that off in Steam, or use another button.
3. **The game may see button presses meant for the overlay.**
   *Likely fix:* InputPlumber, which can sit between the controller and everything else.
4. **Bigscreen updates may clash with Bazzite updates**, because it is added on top of the system.
   *Fix:* roll back, or remove the package.

## Build order

Steps 1 and 2 are done.

1. Build everything: our Bazzite version, controller helper, library and side menu.
2. Test what can be tested in the cloud, with Bigscreen on a virtual screen.
3. Install on the laptop, then run every stage's checks below, starting with Stage 1.
4. Fix what fails.

This replaces the test-first order. The stages below now describe the parts and their checks, so
"only if needed" and "after Stage 1 passes" no longer delay building. Each part can be turned off separately,
because problems between Steam and the controller may only show up on the laptop.

## Vivid

The system is called **Vivid**. Status on 30 December 2026:

| Part | Status |
|---|---|
| 1 to 4, 6, 7, 8 | Built and published. The menu parts passed on a test desktop |
| 5, installer without a desktop | Built. Its automatic test is still to pass |
| Start-up logo | Built. Started twice on a virtual computer, logo seen on screen |

Not tested yet: Wi-Fi and Bluetooth switches, battery, a real keyboard being unplugged, a real controller's X, Y, LB
and RB, how Steam, Discord and Chrome treat the X-only bar, and the hidden boot menu on a real computer.

Every new system now has to start twice on a virtual computer before GitHub publishes it. One extra restart during the
very first start is normal: Bazzite sets itself up for the hardware, then restarts.

To see the boot menu, press Esc or hold Shift while the computer starts. To always show it, delete `/boot/grub2/custom.cfg`.

1. **Only an X on windows.** Turn on Bigscreen's own "Window decorations" setting, with only a close button, and
   stop double-clicking the bar from shrinking the window. Apps still open filling the screen, and full-screen games
   show no bar. The X closes the app normally, straight away.
   *Check each one:* Steam, Discord and Chrome draw their own buttons, and may ignore this.
   **Closing from the side menu** also stops asking "are you sure?". Force quit still asks, with Cancel selected,
   because it can lose unsaved work. This replaces the earlier decision to ask every time.
2. **Name and logos.** Boot menu, system name, network name, Settings, terminal welcome, our Updates page and the app
   store's front page. Remove the Portal, Documentation and Discourse apps, and the announcements.
   The start-up logo is the riskiest one, because it means rebuilding the files the computer starts from. Do it
   last and by itself.
3. **No normal desktop.** Remove Plasma from the login page. Parts of it stay installed because Bigscreen uses them.
   Going back to the previous version replaces it as the repair tool.
4. **Hide the boot menu**, but keep a key that shows it, because it's how you go back if an update won't start.
5. **Installer without a desktop.** A full-screen Vivid welcome page, then the installer. Keep the boot repair button.
   The drive and partition screens stay exactly as Bazzite made them.

6. **Library becomes Apps.** The side menu's Library page is renamed **Apps** and lists every installed app, not just games.
   - Tabs along the top: **All** first, then Games, Internet, Sound & Video, Graphics, Office, Learning, Development,
     Tools, System and Other. They come from the category each app gives itself.
   - A tab only shows if something is in it. An app that fits two groups shows in both.
   - Alphabetical in every tab. Games keep their cover pictures; other apps show their icon.
   - Left and Right move between tabs when you're on them, and Down goes into the apps. LB and RB switch tabs from
     anywhere. Mouse and touch can press a tab.
   - Opens on All. Hidden helper programs that aren't meant to be opened stay out.
   - Selecting an app that's already open switches to it.
   - Settings, Side Menu: "Look for new games" becomes "Look for new apps and games".

7. **Replace the start menu.** It goes with the desktop's taskbar. The side menu (Home button) takes its place, and Apps
   lists everything. Picked by the user:
   - **Search** in Apps: start typing, or press Y on a controller. It searches every app, whichever tab is open.
   - **Favourites** at the top of the side menu, as a row of icons, and as the first row on the home screen (in place
     of recent apps). It's one list: change it in Apps (right-click, long press, or X on a controller) or in the home
     screen's "Edit Home Screen". The side menu shows the first 7.
   - **Home screen**: "Open now" with the open apps (red when one needs attention, hidden when nothing is open), then
     Favourites, ending with an "All apps" tile. The long Applications and Games rows and recent apps are off, but "Edit Home
     Screen" can bring them back.
   - Search also finds settings, files in your home folder and the answers to sums (`64*27`, `15% of 80`).
   - **Options**: hold (or right-click) an app on the home screen, in Favourites or in Apps, or press X in Apps. Open, Close,
     Force quit, Favourites, Move and Uninstall. Uninstall is only there for app store apps and Steam games.
   - **Missed notifications**: a row in the side menu while there are some. Opening an app clears its own.
   - **Updates** show how far they are, what's being downloaded or updated, and why something failed, from the updater's log.
   - **Wallpaper**: a page in Settings with ours and your own pictures, for the home and lock screens.
   - **Picture-in-picture** videos stay small and above apps, but full-screen games cover them. Small windows can be dragged.
   - **Full-size apps** that get dragged by a browser tab go back to full size when you let go (`image/session/keep-full-size`).
   - **Type to search**: typing on the home screen or in the side menu opens the Apps page and searches for it.
   - **Quick switches** in the side menu: Wi-Fi, Bluetooth, night light, do not disturb. One is hidden if the computer
     doesn't have that hardware.
   - **Status** line at the top of the side menu: battery (if there is one), free storage, and "update ready", which
     opens the Updates page. Storage turns red when it's nearly full.
   - Not picked: recently used apps, recent downloads and screenshots.
   - *Check:* the side menu still fits on an 800-pixel-high screen, and X and Y aren't already used in it.

8. **No on-screen keyboard when a real one is connected.** Look for a keyboard at start-up and whenever something is
   plugged in, unplugged or connected by Bluetooth. If there is one, the on-screen keyboard doesn't pop up by itself.
   If the last one goes, it comes back. Bigscreen currently leaves it switched on all the time.
   - Only count real keyboards. Power buttons, controllers, mice and some USB receivers also report themselves as one.
   - A laptop's built-in keyboard counts, so add a way to open the on-screen one by hand for controller use.
   - Settings: Automatic (default), Always, Never.
   - *Check:* the login and lock screens follow the same rule, so you can always type your password.

**Fixed: the side menu quit by itself.** Starting something from the menu (Settings, or
an app from the Library or background list) uses a short KDE job. When it ends while the menu is hidden, Qt thinks the
program is finished and quits it. It counts as a normal exit, so the service doesn't restart it or save a log.
- Fixed with `setQuitLockEnabled(false)` in `menu/src/main.cpp`. The same steps no longer make it quit.
- The menu now also restarts after any exit that wasn't asked for, and logs what gets started from it.
- First reported when using Btrfs Assistant. Opening that app by itself didn't cause it in testing, so recheck it after
  the fix.
- The log no longer lists the VM's "spice vdagent tablet" as a controller, and finds KIO's version.

**Stays as Bazzite:** the hidden system ID and file names (updates and the installer rely on them), the
`universalblue` Secure Boot password (it belongs to their signed kernel), and the download address
`steamos-alternative` (changing it would cut installed systems off from updates, so the builds have it written in). The About page credits Bazzite.

## Decide after the first laptop test

- Using the controller as a mouse in normal apps. First find out what Steam does with the controller, then
  work around it

## Stages

### Stage 0: Safe test system

**You need:** a USB stick for the installer, an external USB 3 SSD (64 GB minimum, 256 GB or more
is better), a controller, and a backup of anything important. The SSD will be erased.

1. Download Bazzite's KDE desktop version for Intel and check its checksum.
2. Make the internal drive unavailable: disable it in the BIOS, or remove it.
   **If neither is possible, stop. We find another safe method before installing.**
3. Start the installer. Before choosing a drive, run this read-only check:

   ```bash
   lsblk -o NAME,SIZE,MODEL,TRAN,MOUNTPOINTS
   ```

   Only the installer stick and external SSD should be listed. If the internal drive appears, stop.
4. Install to the external SSD, then turn the internal drive back on.
5. Choose the SSD from the laptop's boot menu when you want to use it.

**Passes when:** Bazzite starts from the SSD, and Mint still starts normally without it.

**Undo:** unplug the SSD. If you disabled Secure Boot or changed the boot order, change it back.

### Optional: virtual machine rehearsal

Follow `VM-TEST.md` to practise the install and see Bigscreen without touching any real drive.

### Stage 1: Test the riskiest part (no code)

First check that the package exists. This changes nothing:

```bash
rpm-ostree search plasma-bigscreen
```

Then add it. This creates a new version of the system, used after a restart, and keeps the old one:

```bash
rpm-ostree install plasma-bigscreen
```

**Undo**, then restart:

```bash
rpm-ostree uninstall plasma-bigscreen
```

If the system won't start properly, pick the previous version from the boot menu.

After restarting, check that this says 6.8 or newer. If not, stop and tell me:

```bash
rpm -q plasma-bigscreen
```

Choose Bigscreen at the login screen, then test the Home button with:

| Test | Running |
|---|---|
| A | Minecraft and Discord, Steam closed |
| B | The same, with Steam open in the background |
| C | A Steam game and Discord |

If B or C fails, try Steam's own settings before building anything: turn off its desktop controller
layout, and stop the Home button from focusing Steam. Then repeat the test.

If that isn't enough, or you don't want Steam handling controllers at all, close Steam fully and start
it with its controller support off:

```bash
steam -nojoy
```

This lasts until Steam is closed. Also turn Steam Input off for each game. If the tests pass, make it
permanent with a personal copy of Steam's app shortcut (and its autostart entry, if used) that includes
`-nojoy`. **Undo:** delete those copies.

**Passes when**, in all three:
- 20 out of 20 switches to Discord and back work
- the game and voice call keep running
- the home screen can still be navigated by controller
- the game does not react to presses made in the overlay

Also check normal apps in Bigscreen: Chrome and Discord open from the home screen, pop-ups and second
windows can be reached and closed, and typing works with a keyboard and the on-screen keyboard.

**Then we decide:** all pass, skip Stage 2. Some fail, do Stage 2. If Bigscreen itself is unstable,
move the later stages to plain KDE.

### After Stage 1 passes: our own Bazzite version

Build a version of Bazzite with Bigscreen already included, using Universal Blue's template. GitHub builds
it and keeps it in its package storage. Our library, side menu and settings are added as they are finished.
It adds no optional apps; Steam is there because Bazzite includes it.

**Passes when:** a normal Bazzite install can switch to it with one command, Bigscreen starts, and
switching back to normal Bazzite works.

**Undo:** choose the previous version from the boot menu, or switch back to normal Bazzite.

### Stage 2: Controller helper (only if needed)

I build a small background program for whichever risks Stage 1 confirms.

**Passes when:** every Stage 1 test passes, including after unplugging and reconnecting the controller.

**Undo:** one command stops and removes it. It lives in your home folder, not the system.

### Stage 3: One library

I build a script that finds installed Steam games and Minecraft packs, then creates shortcuts for them.
Modrinth and Prism both support launching a pack directly.

**Passes when:** one Steam game, one non-Steam game and one modded pack start from the Games row, and
running the script twice creates no duplicates.

**Undo:** a remove option deletes only shortcuts the script made. It can also preview changes first.

### Stage 4: Side menu

Replace Bigscreen's basic left-side menu with our own, opened by the same Home button. It is our own design
in Bigscreen's style. Sketch, which may change: `sketches/side-menu.png`.

- Time, Wi-Fi, battery and power
- Current game, time played, resume and close. Close game asks first, with Cancel selected by default
  (`sketches/side-menu-close-game.png`). There is no close-app button shortcut
- Closing sends a normal close request, like clicking a window's X, so the game can save and exit. The menu
  never force-quits anything by itself
- Open apps: anything with a window, including minimized ones
- In the background: apps with a tray icon but no window, then apps still running with neither. System
  services are left out
- Every app row has a small ✕ (normal close) and a force-quit button; the current game has force quit
  too. Force quit always asks first (`sketches/side-menu-force-quit.png`)
- Force quit must stop only the chosen app, for example a Steam game without stopping Steam
- Home, Library and Settings
- Volume, brightness and music controls (previous, play/pause, next)

**Order and switching**
- Both app lists are alphabetical, and the current game is in the list too. Opening or viewing an app never
  changes the order
- Double-tap Home goes to the next open app in that order, then wraps round: Chrome, Discord, Minecraft,
  Chrome. Alt+Tab uses the same order. Background apps are skipped because they have no window

**Focus**
- Opening the menu takes focus from the current app, as if you had clicked another window, without hiding
  it. Games that pause on lost focus, such as Minecraft, then show their pause menu
- Controller presses used in the menu must not reach the game

**Needs attention**
- An app that asks for attention or sends a notification turns red in the menu, with a "Needs attention" label, and stays red until
  you view it

**Notification overlay** (`sketches/notification-overlay.png`)
- A notification from another app shows as a small card in the top-right corner for about 5 seconds, over
  games too. The app you are already viewing doesn't show one
- It never takes focus, pauses the game or uses controller presses. Click or tap it to open the app; with a
  controller, open the menu and pick the red app
- On by default. Settings can turn it off for games or for single apps; those apps still turn red
- Bigscreen's code has no notification pop-ups of its own, so we build this part

**Sound page** (`sketches/sound.png`)
- Choose the default speaker and microphone, and set each app's volume

**Settings** (`sketches/settings-notifications.png`)
- Opens full screen. Includes notifications: which apps can show pop-ups, whether they show during games,
  and recent ones

**Screenshot app** (`sketches/screenshot-app.png`)
- Print Screen captures the screen without saving it or interrupting the game
- A Screenshot app joins the open apps in red. It shows the picture with Copy, Save to disk and Cancel
- Nothing is written to disk unless you choose Save. Several screenshots wait in the same app

**Passes when:** it opens over a game, apps appear under the right heading, force quit stops only the
chosen app, every item works by controller, keyboard, mouse and touch, and
closing it returns to the game. Controls your hardware lacks are hidden.

**Undo:** switch back to normal Bazzite, or pick the previous version in the boot menu.

### Stage 5: Everyday use

Add automatic login and Discord at startup, if you want them.

**Passes when:**
- the game and Discord survive 5 out of 5 sleep/resume cycles
- a Minecraft pack and an offline-capable Steam game start with Wi-Fi off
- FPS in the same Minecraft scene is within 5% of the normal KDE desktop
- one full evening passes without needing a terminal

### Later: handheld

On a Deck or Legion Go S, repeat Stage 1, then test built-in controls, power limits and sleep.

## Still unconfirmed

- That the current Bazzite version offers a working Bigscreen package. Users report it installs;
  Stage 1 checks this first.
- Whether your laptop can disable its internal drive.
- How Steam's Home button setting behaves in Bigscreen.
