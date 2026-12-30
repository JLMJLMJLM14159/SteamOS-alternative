#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Run the text installer as a person would: press "b" (begin) until it starts, and to close it at the end."""
import os
import pty
import select
import signal
import sys
import time

LIMIT = 40 * 60
pid, screen = pty.fork()
if pid == 0:
    os.execvp(sys.argv[1], sys.argv[1:])
started = pressed = time.monotonic()
while time.monotonic() - started < LIMIT:
    if select.select([screen], [], [], 1)[0]:
        try:
            text = os.read(screen, 65536)
        except OSError:  # it closed
            break
        if not text:
            break
        os.write(1, text)
    if time.monotonic() - pressed > 20:
        pressed = time.monotonic()
        try:
            os.write(screen, b"b\n")
        except OSError:
            break
else:
    print("TEST: the installer took too long", flush=True)
    os.kill(pid, signal.SIGKILL)
sys.exit(os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1]) & 255)
