#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""fmhub.json, the card The Firmware Hub shows: held to the hub's written rules (thefirmwarehub.com/fmhub.md, as read on 1 January 2027) and to what this
repository really is. No network, Python alone. The hub has the last word: its own "Check your file" is in docs/RELEASING.md.

    python3 tests/fmhub_test.py"""
import json
import re
import struct
import subprocess
import sys
import tomllib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
ALLOWED = {"what", "author", "kinds", "play", "devices", "editor", "video", "cheat", "image", "color", "sounds", "verify", "smk37"}
KINDS = {"synth", "groove", "drums", "chords", "tracker", "other"}
CARRIED = (".wav", ".aif", ".aiff", ".flac", ".mp3", ".ogg", ".m4a", ".syx", ".sf2")
fails = 0


def check(what, ok, got=""):
    global fails
    print(f"  {'ok  ' if ok else 'FAIL'} {what}" + (f": {got}" if not ok and got != "" else ""), flush=True)
    fails += not ok


def png_size(b):
    return struct.unpack(">II", b[16:24]) if b[:8] == b"\x89PNG\r\n\x1a\n" else None


def main():
    card = json.loads((ROOT / "fmhub.json").read_text())
    toml = tomllib.loads((ROOT / "app/fm1.toml").read_text())
    said = {k: v for t in [toml, *[v for v in toml.values() if isinstance(v, dict)]] for k, v in t.items()}      # (wherever fm1.toml keeps them)
    check("only fields the hub knows, and the three a new card needs", set(card) <= ALLOWED and {"what", "kinds", "image"} <= set(card), sorted(set(card) - ALLOWED))
    what = card.get("what", "")
    check("what: 20 to 300 characters, and the hub asks for 150 to 280", 150 <= len(what) <= 280, len(what))
    check("what: plain words, no links, no code", not re.search(r"[<>{}`]|https?:|www\.|\b[\w-]+\.(com|cc|org|net|io|dev)\b", what), what)
    check("what: nothing for sale", not re.search(r"\b(buy|price|discount|sponsor|donat\w*)\b", what, re.I), what)
    author = card.get("author", "")
    check("author: the name the package has", 2 <= len(author) <= 60 and author == said.get("author"), (author, said.get("author")))
    check("kinds: one the hub has", isinstance(card.get("kinds"), list) and len(card["kinds"]) >= 1 and card["kinds"][0] in KINDS, card.get("kinds"))
    check("its links are https", all(str(card[k]).startswith("https://") for k in ("play", "editor", "video", "cheat") if k in card))
    check("color: #RRGGBB, and bright enough for a dark page", bool(re.fullmatch(r"#[0-9A-Fa-f]{6}", card.get("color", "#FFFFFF")))
          and max(int(card.get("color", "#FFFFFF")[i:i + 2], 16) for i in (1, 3, 5)) >= 0xA0, card.get("color"))
    image = card.get("image", "")
    f = ROOT / image
    tracked = subprocess.run(["git", "ls-files", "--error-unmatch", image], cwd=ROOT, capture_output=True).returncode == 0
    size = png_size(f.read_bytes()) if f.is_file() else None
    check("image: a path in the repository, a square PNG of 240 to 1024, 300 KB at most", not re.match(r"https?:|/", image) and tracked and size is not None
          and size[0] == size[1] and 240 <= size[0] <= 1024 and f.stat().st_size <= 300_000, (image, size))
    check("image: the screen the package shows too", image == said.get("screenshot"), (image, said.get("screenshot")))
    sounds = card.get("sounds", "")
    check("sounds: one of the hub's answers, 300 characters at most, no links", len(sounds) <= 300 and not re.search(r"https?:|www\.", sounds)
          and bool(re.match(r"($|none\b|own\b|CC0: |public domain: |licensed: )", sounds)), sounds)
    carried = [p for p in subprocess.run(["git", "ls-files"], cwd=ROOT, capture_output=True, text=True).stdout.split("\n") if p.lower().endswith(CARRIED)]
    check("sounds: not \"none\" while the repository carries recordings", not carried or not re.match(r"($|none\b)", sounds), carried)
    check("verify: only a code the hub gave, never one made up here", "verify" not in card or bool(re.fullmatch(r"hub-[0-9a-f]{6,}", card["verify"])), card.get("verify"))
    print("fmhub.json: as the hub's rules ask" if not fails else f"fmhub.json: {fails} FAILED")
    return 1 if fails else 0


if __name__ == "__main__":
    sys.exit(main())
