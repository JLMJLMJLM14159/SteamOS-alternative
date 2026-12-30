#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Run the text installer as a person would: read the screen, confirm the drive page, begin, and close it at the end.

The drive is already chosen in the answers install.sh writes. This only presses "continue" on the drive page, and
never picks a drive itself.
"""
import os
import pty
import re
import select
import signal
import sys
import time

LIMIT = 40 * 60  # for the whole install
QUIET = float(os.environ.get("QUIET", 3))  # how long the screen must stay still before answering
TRIES = 4  # visits to the drive page before giving up


def answer(screen, visits):
    """The key to press for what's on screen, or None to keep waiting."""
    text = " ".join(re.sub(r"\x1b\[[0-9;?]*[a-zA-Z]", "", screen).split())
    if re.search(r"press enter[^.]*[.:]?$", text, re.I):
        return ""
    if not text.endswith("]:"):
        return None
    question = text[text.rfind("Please make a selection"):]
    if "to begin" in question:
        drive = re.search(r"(\d+)\) \[(.)\] Installation Destination", text)
        if not drive or "Processing..." in text:
            return "r"
        if drive[2] == "x":
            return "b"
        return drive[1] if visits < TRIES else "stuck"
    if "to continue" in question:
        return "c"
    return "stuck"


def main():
    pid, terminal = pty.fork()
    if pid == 0:
        os.execvp(sys.argv[1], sys.argv[1:])
    started = changed = time.monotonic()
    screen, visits, problem = "", 0, "the installer took too long"
    while time.monotonic() - started < LIMIT:
        if select.select([terminal], [], [], 0.5)[0]:
            try:
                text = os.read(terminal, 65536)
            except OSError:  # it closed
                text = b""
            if not text:
                problem = None
                break
            os.write(1, text)
            screen = (screen + text.decode("utf-8", "replace"))[-20000:]
            changed = time.monotonic()
        elif time.monotonic() - changed > QUIET:
            key = answer(screen, visits)
            changed = time.monotonic()
            if key == "stuck":
                problem = "the installer asked something this test can't answer"
                break
            if key is not None:
                visits += key.isdigit()
                screen = ""
                os.write(terminal, key.encode() + b"\n")
    if problem:
        print(f"\nTEST: {problem}", flush=True)
        os.kill(pid, signal.SIGKILL)
    sys.exit(os.waitstatus_to_exitcode(os.waitpid(pid, 0)[1]) & 255)


if __name__ == "__main__":
    main()
