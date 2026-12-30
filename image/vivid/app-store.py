#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-2.0-or-later
"""Take Bazzite's name out of the app store's front page and messages. Usage: app-store.py FOLDER"""
import pathlib
import re
import sys

folder = pathlib.Path(sys.argv[1])


def without(lines, *keys):
    """Leave out these YAML keys and everything indented under them."""
    kept, inside = [], None
    for line in lines:
        indent = len(line) - len(line.lstrip())
        if inside is not None and (not line.strip() or indent > inside):
            continue
        inside = indent if line.strip() in keys else None
        if inside is None:
            kept.append(line)
    return kept


page = folder / "content.yaml"
page.write_text("\n".join(without(page.read_text().splitlines(), "- banner:", "subtitle:")) + "\n")
messages = folder / "main.yaml"
text = messages.read_text()
# This would replace our system with a different one.
text = re.sub(r"\n\n +Alternatively, you can rebase to Bazzite DX.*?(?=\n +[a-z]{2}(_[A-Z]{2})?: )", "", text, flags=re.S)
messages.write_text(re.sub(r"Bazzite(?! DX)", "Vivid", text))
