# Try it in a virtual machine first

A VM runs Bazzite inside a window on Mint. It uses a file as its disk, so it can't see or erase your real
drive as long as you never attach a physical disk to it.

**Good for:** practising the install, seeing Bigscreen, testing app switching, the library and the menus.
**Not good for:** game performance, sleep, or the final controller and Steam tests. Those need the real laptop.

**You need:** ideally 16 GB of memory (the VM needs 8 GB) and about 70 GB free.

1. Check that your laptop supports it. This only reads information:

   ```bash
   ls -l /dev/kvm
   ```

   If it says "No such file", turn on virtualisation (Intel VT-x) in the BIOS.
2. Install the VM app:

   ```bash
   sudo apt install virt-manager
   ```

   **Undo:** delete the VM in the app first, then run:

   ```bash
   sudo apt remove virt-manager
   ```
3. Download Bazzite and check it, using step 2 of `STAGE-0-INSTALL.md` (skip the USB stick).
4. In Virtual Machine Manager, create a VM from the downloaded file with 8 GB memory, 4 processors and
   a **new 64 GB disk image**. Never choose a physical drive such as `/dev/nvme0n1` or `/dev/sda`.
5. Tick **Customise configuration before install** and set Firmware to a **UEFI** option without
   Secure Boot.
6. Install Bazzite. The only drive offered should be the 64 GB virtual one.
7. Follow Stage 1 in `PLAN.md` to add Bigscreen.

Tell me the version it installed. This only reads information:

```bash
rpm -q plasma-bigscreen
```

**Undo everything:** delete the VM and tick the box to delete its storage.
