# SPDX-License-Identifier: GPL-2.0-or-later
import importlib.machinery
import importlib.util
import os
import sqlite3
import struct
import sys
from pathlib import Path

import pytest

sys.dont_write_bytecode = True
TOOL = Path(__file__).parent.parent / "console-library"
loader = importlib.machinery.SourceFileLoader("console_library", str(TOOL))
spec = importlib.util.spec_from_loader("console_library", loader)
lib = importlib.util.module_from_spec(spec)
sys.modules["console_library"] = lib
loader.exec_module(lib)


def has_all(_):
    return True


def names(games):
    return [g.name for g in games]


def write(path, text):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_bytes(text) if isinstance(text, bytes) else path.write_text(text)


def manifest(appid, name, flags=4):
    return f'"AppState"\n{{\n\t"appid"\t\t"{appid}"\n\t"name"\t\t"{name}"\n\t"StateFlags"\t"{flags}"\n}}\n'


def steam(home):
    return home / ".local/share/Steam"


def test_steam_games_across_drives(tmp_path):
    other = tmp_path / "games drive"
    write(steam(tmp_path) / "steamapps/libraryfolders.vdf",
          f'"libraryfolders"\n{{\n"0"\n{{\n"path" "{steam(tmp_path)}"\n}}\n"1"\n{{\n"path" "{other}"\n}}\n}}')
    write(steam(tmp_path) / "steamapps/appmanifest_10.acf", manifest(10, 'The \\"Best\\" Game'))
    write(steam(tmp_path) / "steamapps/appmanifest_11.acf", manifest(11, "Still downloading", 1026))
    write(steam(tmp_path) / "steamapps/appmanifest_12.acf", manifest(12, "Proton Experimental"))
    write(steam(tmp_path) / "steamapps/appmanifest_13.acf", manifest(13, "Protonaut"))
    write(steam(tmp_path) / "steamapps/appmanifest_14.acf", '"AppState" { "appid"')
    write(other / "steamapps/appmanifest_20.acf", manifest(20, "On the other drive"))
    games = lib.find_games(tmp_path, has_all)
    assert names(games) == ["On the other drive", "Protonaut", 'The "Best" Game']
    assert games[0].command == ("steam", "steam://rungameid/20")


def test_steam_found_twice_is_listed_once(tmp_path):
    write(steam(tmp_path) / "steamapps/appmanifest_10.acf", manifest(10, "Game"))
    (tmp_path / ".steam").mkdir()
    (tmp_path / ".steam/steam").symlink_to(steam(tmp_path))
    assert names(lib.find_games(tmp_path, has_all)) == ["Game"]


def shortcut(index, appid, name, hidden=0):
    return (b"\0" + str(index).encode() + b"\0" + b"\x02appid\0" + struct.pack("<I", appid)
            + b"\x01AppName\0" + name.encode() + b"\0" + b"\x02IsHidden\0" + struct.pack("<I", hidden)
            + b"\0tags\0\x08" + b"\x08")


def test_non_steam_games(tmp_path):
    (steam(tmp_path) / "steamapps").mkdir(parents=True)
    data = b"\0shortcuts\0" + shortcut(0, 0x80000001, "My emulator") + shortcut(1, 5, "Hidden", 1) + b"\x08\x08"
    write(steam(tmp_path) / "userdata/1/config/shortcuts.vdf", data)
    write(steam(tmp_path) / "userdata/2/config/shortcuts.vdf", data[:20])  # damaged file
    games = lib.find_games(tmp_path, has_all)
    assert names(games) == ["My emulator"]
    assert games[0].command[1] == f"steam://rungameid/{(0x80000001 << 32) | 0x02000000}"


def modrinth_db(home, hidden_table=True):
    path = home / ".var/app/com.modrinth.ModrinthApp/data/ModrinthApp/app.db"
    path.parent.mkdir(parents=True)
    db = sqlite3.connect(path)
    db.execute("CREATE TABLE instances (id TEXT, name TEXT, icon_path TEXT, install_stage TEXT)")
    db.executemany("INSERT INTO instances VALUES (?,?,NULL,?)", [
        ("abc-1", "Big Pack", "installed"), ("abc-2", "Half Pack", "pack_installing"),
        ("abc-3", "Hidden Pack", "installed"), ("../evil", "Odd id", "installed")])
    if hidden_table:
        db.execute("CREATE TABLE hidden_instances (user_id TEXT, instance_id TEXT)")
        db.execute("INSERT INTO hidden_instances VALUES ('u','abc-3')")
    db.commit()
    return db


def test_modrinth_while_app_is_open(tmp_path):
    db = modrinth_db(tmp_path)
    db.execute("PRAGMA journal_mode=WAL")
    games = lib.find_games(tmp_path, has_all)
    assert names(games) == ["Big Pack"]
    assert games[0].command == ("flatpak", "run", "com.modrinth.ModrinthApp", "modrinth://launch/instance/abc-1")


def test_modrinth_without_hidden_table(tmp_path):
    modrinth_db(tmp_path, hidden_table=False)
    assert names(lib.find_games(tmp_path, has_all)) == ["Big Pack", "Hidden Pack"]


@pytest.mark.parametrize("text", ["InstanceType=OneSix\nname=100% Pack\niconKey=cool\n",
                                  "[General]\nname=100% Pack\niconKey=cool\n"])
def test_prism(tmp_path, text):
    root = tmp_path / ".local/share/PrismLauncher"
    write(root / "instances/my pack/instance.cfg", text)
    write(root / "icons/cool.png", "x")
    (game,) = lib.find_games(tmp_path, has_all)
    assert (game.name, game.command, game.icon) == (
        "100% Pack", ("prismlauncher", "--launch", "my pack"), str(root / "icons/cool.png"))
    assert 'Exec=prismlauncher --launch "my pack"\n' in lib.entry_text(game)


def test_names_cannot_add_lines_or_commands():
    text = lib.entry_text(lib.Game("k", "Bad\nExec=rm -rf /\nName=x", ("run", 'a"; $(b) `c` \\ 50%', "")))
    assert [line.split("=")[0] for line in text.splitlines()[1:]] == [
        "Type", "Name", "Exec", "Icon", "Categories", "Terminal", "X-Console-Library"]
    assert r'''Exec=run "a\\"; \\$(b) \\`c\\` \\\\ 50%%" ""''' in text


def test_sync_adds_updates_removes_and_spares_other_files(tmp_path):
    folder = tmp_path / "applications"
    one, two = lib.Game("a-1", "One", ("one",)), lib.Game("a-2", "Two", ("two",))
    assert lib.sync(folder, [one, two], dry_run=True) == [("add", "One"), ("add", "Two")]
    assert not folder.exists()
    lib.sync(folder, [one, two])
    assert len(list(folder.iterdir())) == 2
    assert lib.sync(folder, [one, two]) == []
    write(folder / "my-own.desktop", "[Desktop Entry]\nName=Mine\n")
    write(folder / "console-library-mine.desktop", "[Desktop Entry]\nName=Also mine\n")
    renamed = lib.Game("a-1", "One again", ("one",))
    assert lib.sync(folder, [renamed]) == [("remove", "console-library-a-2.desktop"), ("update", "One again")]
    assert lib.sync(folder, []) == [("remove", "console-library-a-1.desktop")]
    assert sorted(p.name for p in folder.iterdir()) == ["console-library-mine.desktop", "my-own.desktop"]


def test_different_games_never_share_a_file():
    keys = ["prism-a b", "prism-a_b", "prism-a/b", "prism-a_20_b", "prism-é"]
    assert len({lib.file_name(lib.Game(k, "x", ())) for k in keys}) == len(keys)


def test_command_line(tmp_path, monkeypatch, capsys):
    monkeypatch.setenv("HOME", str(tmp_path))
    monkeypatch.delenv("XDG_DATA_HOME", raising=False)
    modrinth_db(tmp_path)
    lib.main(["--dry-run"])
    assert "would add: Big Pack" in capsys.readouterr().out
    lib.main([])
    made = tmp_path / ".local/share/applications/console-library-modrinth-abc-1.desktop"
    assert made.is_file() and os.access(made, os.R_OK)
    lib.main(["--remove"])
    assert not made.exists()
