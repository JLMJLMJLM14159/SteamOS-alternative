# Stage 0: Put Bazzite on an external SSD

Goal: Bazzite runs from the external SSD, and your Mint drive is never touched.

**The one rule:** don't open the installer while the laptop's internal drive is visible.
If anything looks different from this guide, stop and ask. Nothing is erased until you confirm
the final screen of the installer (step 5) or write the USB stick (step 2).

## You need

- USB stick, 16 GB or more, USB 3 if possible (**will be erased**)
- External USB 3 SSD, 64 GB minimum, 256 GB or more is better (**will be erased**)
- Laptop with at least 8 GB of memory
- Your controller, for Stage 1
- A backup of anything important on Mint

Bazzite's stated requirement is an internal SSD. An external one is a compromise for testing: it
usually works, but a slow SSD, cable or port will make everything feel slow.

## 1. Check that you can hide the internal drive

Do this first. If it isn't possible, there's no point downloading anything yet.

1. In Mint, note your internal drive's name and size. This command only reads information:

   ```bash
   lsblk -o NAME,SIZE,MODEL,TRAN,MOUNTPOINTS
   ```

   The internal drive is the one with `/` listed under it.
2. Restart into the BIOS (often F2, Del, F10 or Esc).
3. Take a photo of each settings page before changing it.
4. Look for an option to **disable** the internal SSD, NVMe drive or M.2 slot.

**Don't** choose anything called erase, format, sanitise or secure erase. **Don't** switch the storage
mode between RAID, RST, VMD and AHCI, because that can stop Mint from starting.

- **Found it:** leave the drive on for now, exit without saving, and continue.
- **Not there:** the other option is physically removing the drive, if you're comfortable opening
  the laptop. If not, stop here and send me the laptop model.

## 2. Make the installer

Keep the external SSD **unplugged** for this step.

1. Go to https://download.bazzite.gg and choose:
   - Hardware: **laptop**
   - Graphics: **Intel**
   - Desktop: **KDE Plasma**
   - Steam Gaming Mode: **No**
2. Work out the download's checksum. This only reads the file:

   ```bash
   sha256sum ~/Downloads/bazzite*.iso
   ```

   Compare it with the checksum on the download page. If they differ, delete the file and download again.
3. Install Fedora Media Writer. This adds an app to Mint:

   ```bash
   flatpak install flathub org.fedoraproject.MediaWriter
   ```

   **Undo** at any time:

   ```bash
   flatpak uninstall org.fedoraproject.MediaWriter
   ```
4. Open it, choose the downloaded file, and choose the USB stick. Check the name and size, then write it.
   **This erases the stick.**

## 3. Hide the internal drive

1. Shut the laptop down completely.
2. Disable the internal drive in the BIOS, or remove it with the power disconnected.
3. While in the BIOS, note whether **Secure Boot** is on. You don't need to change it.
4. Plug in the USB stick and the external SSD.

## 4. Start the installer and check the drives

1. Open the boot menu (often F12, F9 or Esc) and choose the USB stick.
2. When the Bazzite desktop appears, **don't open the installer yet**. Open a terminal and run:

   ```bash
   lsblk -o NAME,SIZE,MODEL,TRAN,MOUNTPOINTS
   ```

3. You should see only the USB stick and external SSD. Names like `loop0` or `zram0` are normal.

**If your internal drive is listed, shut down and stop here.**

This is also a good time to check that Wi-Fi, sound and the touchpad work. Don't judge game
performance yet; Bazzite says it isn't accurate when running from the installer.

## 5. Install

1. Open the installer, then set your language, time zone and keyboard.
2. Choose the **external SSD**. Check its size and model.
3. Use the automatic option for the whole drive.
4. Skip disk encryption unless you want it. If you use it, a lost password means lost data.
5. Create your user account and password.
6. Read the final summary. It should mention only the external SSD. Then install.
7. Restart when it finishes, and remove the USB stick as the laptop starts again.

**If a blue screen offers `Enroll MOK`:** this lets Bazzite work with Secure Boot. Choose `Enroll MOK`
and enter `universalblue`. The password won't show as you type. If Secure Boot is off, choose
`Continue boot`.

**If you see `bad shim signature`:** Secure Boot is on but that step was missed. Stop and tell me,
and we'll fix it.

## 6. Bring Mint back

1. Start Bazzite once with the internal drive still hidden, to confirm it works by itself.
2. Shut down, then re-enable or refit the internal drive.
3. Unplug the external SSD and start the laptop. **Mint should start normally.**
4. Shut down, plug the SSD in, and choose it from the boot menu. **Bazzite should start.**

From now on, Bazzite can see the internal drive. Its file manager may list it. Leave it alone, and
don't run disk tools on it.

## Stage 0 passes when

- [ ] Mint starts with the SSD unplugged
- [ ] Bazzite starts from the SSD
- [ ] Wi-Fi, sound and touchpad work in Bazzite
- [ ] Steam opens
- [ ] Closing the lid and reopening it wakes the laptop

Don't install Bigscreen yourself. [Stage 1](STAGE-1-SWITCH.md) adds it.

## Undo everything

1. Unplug the SSD. Mint is as it was.
2. If the boot order changed, put Mint back at the top in the BIOS.
3. The SSD can be erased and reused, from Mint, whenever you like.
4. If you enrolled the Secure Boot key, it stays in the laptop's firmware. It's harmless to leave.
   Ask me if you want it removed.

## What to send me

- The checklist above, with anything that failed
- The output of these commands in Bazzite. They only read information:

```bash
rpm-ostree status
```

```bash
plasmashell --version
```

```bash
rpm-ostree search plasma-bigscreen
```
