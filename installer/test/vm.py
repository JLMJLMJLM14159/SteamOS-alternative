#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Install the ISO on a virtual computer, start the result, log in, and save screenshots and logs.

A second virtual drive stands in for one that must not be touched, and is compared before and after.
Usage: vm.py tour|install ISO FOLDER
tour photographs the installer's own screens and never installs.
"""
import base64
import hashlib
import json
import os
import pathlib
import shutil
import socket
import subprocess
import sys
import time

part, iso, work = sys.argv[1], pathlib.Path(sys.argv[2]), pathlib.Path(sys.argv[3])
here = pathlib.Path(__file__).resolve().parent
results = work / "results"
results.mkdir(parents=True, exist_ok=True)

UNIT = """[Unit]
Description=Test
[Service]
Type=exec
ExecStart=/bin/sh -c 'mkdir -p /run/kit && mount -o ro -L TESTKIT /run/kit && exec bash /run/kit/{script}'
"""


class Machine:
    def __init__(self, name, script, drives):
        self.name = name
        self.log = results / f"{name}.log"
        qmp = work / f"{name}.sock"
        qmp.unlink(missing_ok=True)
        secrets = {"systemd.extra-unit.test.service": UNIT.format(script=script),
                   "systemd.unit-dropin.multi-user.target": "[Unit]\nWants=test.service\n"}
        command = ["qemu-system-x86_64", "-machine", "q35,accel=kvm", "-cpu", "host", "-smp", "4", "-m", "10G",
                   "-drive", f"if=pflash,format=raw,readonly=on,file={FIRMWARE}", "-drive", f"if=pflash,format=raw,file={work}/vars.fd",
                   "-device", "virtio-vga,xres=1280,yres=800", "-display", "none", "-serial", f"file:{self.log}",
                   "-device", "qemu-xhci", "-device", "usb-tablet", "-nic", "user,model=virtio-net-pci",
                   "-qmp", f"unix:{qmp},server,nowait",
                   "-drive", f"if=none,id=kit,format=raw,readonly=on,file={work}/kit.img", "-device", "virtio-blk-pci,drive=kit,serial=kit"]
        for key, value in secrets.items():
            command += ["-smbios", f"type=11,value=io.systemd.credential.binary:{key}={base64.b64encode(value.encode()).decode()}"]
        self.process = subprocess.Popen(command + drives)
        for _ in range(50):
            time.sleep(0.2)
            if qmp.exists():
                break
        self.socket = socket.socket(socket.AF_UNIX)
        self.socket.connect(str(qmp))
        self.reader = self.socket.makefile()
        self.reader.readline()
        self.ask("qmp_capabilities")

    def ask(self, command, **arguments):
        self.socket.sendall(json.dumps({"execute": command, "arguments": arguments}).encode() + b"\n")
        while True:
            answer = json.loads(self.reader.readline())
            if "return" in answer or "error" in answer:
                return answer

    def picture(self, name):
        if self.process.poll() is None:
            self.ask("screendump", filename=str(work / "shot.ppm"))
            time.sleep(0.5)
            subprocess.run(["convert", work / "shot.ppm", results / f"{self.name}-{name}.png"], check=False)

    def press(self, *keys):
        for key in keys:
            self.ask("send-key", keys=[{"type": "qcode", "data": part} for part in key.split("+")])
            time.sleep(0.25)

    def click(self, x, y):
        """x and y are pixels in the 1280x800 screenshots."""
        self.ask("input-send-event", events=[{"type": "abs", "data": {"axis": axis, "value": value}} for axis, value in (("x", x * 32767 // 1280), ("y", y * 32767 // 800))])
        for down in (True, False):
            time.sleep(0.2)
            self.ask("input-send-event", events=[{"type": "btn", "data": {"button": "left", "down": down}}])

    def said(self, text):
        return self.log.exists() and f"TEST: {text}\n" in self.log.read_text(errors="replace").replace("\r", "")

    def wait(self, text, seconds):
        end = time.time() + seconds
        while time.time() < end:
            if self.said(text):
                return
            if self.process.poll() is not None or any(self.said(f) for f in ("failed to install", "failed to log in", "failed, no target drive")):
                break
            time.sleep(3)
        if self.said(text):
            return
        self.picture("stuck")
        self.stop(1)
        self.show()
        sys.exit(f"FAILED: {self.name} never said {text!r}")

    def stop(self, seconds=240):
        try:
            self.process.wait(seconds)
        except subprocess.TimeoutExpired:
            self.process.kill()

    def show(self):
        print(f"===== {self.name} =====\n" + self.log.read_text(errors="replace")[-20000:] if self.log.exists() else "no log")


def fingerprint(path):
    with open(path, "rb") as file:
        return hashlib.file_digest(file, "sha256").hexdigest()


FIRMWARE = next(p for p in ("/usr/share/OVMF/OVMF_CODE_4M.fd", "/usr/share/OVMF/OVMF_CODE.fd") if os.path.exists(p))
shutil.copy(FIRMWARE.replace("CODE", "VARS"), work / "vars.fd")
run = lambda *command: subprocess.run(command, check=True)
run("truncate", "-s", "80G", work / "target.img")
run("truncate", "-s", "32M", work / "kit.img")
run("mkfs.vfat", "-n", "TESTKIT", work / "kit.img")
run("mcopy", "-i", work / "kit.img", here / "install.sh", here / "check.sh", here / "tour.sh", here / "begin.py", "::")
# A stand-in for a drive with Linux on it
run("truncate", "-s", "3G", work / "other.img")
run("sgdisk", "-n1:0:+200M", "-t1:ef00", "-n2:0:0", work / "other.img")
run("mkfs.ext4", "-q", "-F", "-L", "mint", "-E", f"offset={201 * 1024 * 1024}", work / "other.img", "2800M")
before = fingerprint(work / "other.img")

target = ["-drive", f"if=none,id=target,format=raw,cache=unsafe,discard=unmap,file={work}/target.img", "-device", "virtio-blk-pci,drive=target,serial=target,bootindex=2"]
other = ["-drive", f"if=none,id=other,format=raw,file={work}/other.img", "-device", "virtio-blk-pci,drive=other,serial=other"]
stick = ["-drive", f"if=none,id=stick,format=raw,readonly=on,file={iso}", "-device", "usb-storage,drive=stick,removable=on,bootindex=1"]

if part == "tour":
    machine = Machine("tour", "tour.sh", target + other + stick)
    time.sleep(12)
    machine.picture("00-starting")
    machine.wait("ready", 600)
    machine.picture("01-welcome")
    time.sleep(15)
    machine.picture("02-welcome")
    machine.press("ret")  # Install Vivid is already selected
    for number in range(3, 8):
        time.sleep(15)
        machine.picture(f"{number:02}-installer")
    machine.stop(1)
    machine.show()
    sys.exit()

machine = Machine("1-installer", "install.sh", target + other + stick)
time.sleep(25)
machine.picture("starting")
machine.wait("ready", 600)
machine.picture("welcome")
machine.wait("installed", 2600)
machine.stop()
machine.show()
if fingerprint(work / "other.img") != before:
    sys.exit("FAILED: the installer changed the other drive")
print("The other drive is unchanged.")

machine = Machine("2-installed", "check.sh", target + other)
time.sleep(20)
machine.picture("starting")
machine.wait("ready", 600)
machine.picture("login")
machine.press(*"tester", "ret")
machine.wait("logged in", 240)
machine.picture("home")
machine.wait("checked", 120)
machine.press("meta_l")
time.sleep(4)
machine.picture("side-menu")
machine.wait("apps page", 90)
machine.picture("apps")
machine.stop()
machine.show()
print("PASSED: installed, started and logged in.")
