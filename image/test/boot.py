#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Start a disk with the new system on a virtual computer, twice, and check the login page appears both times.

Usage: boot.py DISK FOLDER
"""
import base64
import json
import os
import pathlib
import shutil
import socket
import subprocess
import sys
import time

disk, work = pathlib.Path(sys.argv[1]), pathlib.Path(sys.argv[2])
work.mkdir(parents=True, exist_ok=True)
here = pathlib.Path(__file__).resolve().parent
log = work / "system.log"
qmp = work / "qmp.sock"
script = base64.b64encode((here / "check.sh").read_bytes()).decode()
unit = "[Unit]\nDescription=Test\n[Service]\nType=exec\nImportCredential=testscript\nExecStart=/usr/bin/bash ${CREDENTIALS_DIRECTORY}/testscript\n"
credentials = {"testscript": base64.b64decode(script).decode(), "systemd.extra-unit.test.service": unit,
               "systemd.unit-dropin.multi-user.target": "[Unit]\nWants=test.service\n"}
firmware = next(p for p in ("/usr/share/OVMF/OVMF_CODE_4M.fd", "/usr/share/OVMF/OVMF_CODE.fd") if os.path.exists(p))
shutil.copy(firmware.replace("CODE", "VARS"), work / "vars.fd")
command = ["qemu-system-x86_64", "-machine", "q35,accel=kvm", "-cpu", "host", "-smp", "4", "-m", "8G",
           "-drive", f"if=pflash,format=raw,readonly=on,file={firmware}", "-drive", f"if=pflash,format=raw,file={work}/vars.fd",
           "-device", "virtio-vga,xres=1280,yres=800", "-display", "none", "-serial", f"file:{log}",
           "-nic", "user,model=virtio-net-pci", "-qmp", f"unix:{qmp},server,nowait",
           "-drive", f"if=virtio,format=raw,cache=unsafe,file={disk}"]
for key, value in credentials.items():
    command += ["-smbios", f"type=11,value=io.systemd.credential.binary:{key}={base64.b64encode(value.encode()).decode()}"]
machine = subprocess.Popen(command)
while not qmp.exists():
    time.sleep(0.2)
connection = socket.socket(socket.AF_UNIX)
connection.connect(str(qmp))
reader = connection.makefile()


def ask(name, **arguments):
    connection.sendall(json.dumps({"execute": name, "arguments": arguments}).encode() + b"\n")
    while line := reader.readline():
        if "return" in (answer := json.loads(line)) or "error" in answer:
            return


reader.readline()
ask("qmp_capabilities")
end = time.time() + 900
number = 0
while machine.poll() is None and time.time() < end:
    # Often at first, to catch the start-up logo
    try:
        ask("screendump", filename=str(work / "shot.ppm"))
    except OSError:  # it has just turned itself off
        break
    subprocess.run(["convert", work / "shot.ppm", work / f"{number:03}.png"], check=False)
    number += 1
    time.sleep(2 if number < 40 else 8)
try:
    machine.wait(20)
except subprocess.TimeoutExpired:
    machine.kill()
text = log.read_text(errors="replace") if log.exists() else ""
print(text[-15000:])
started = text.count("TEST: started")
if started < 2:
    sys.exit(f"FAILED: the login page appeared {started} times out of 2")
print("PASSED: started twice.")
