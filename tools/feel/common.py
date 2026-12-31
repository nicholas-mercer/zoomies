# SPDX-License-Identifier: GPL-3.0-only
"""What the tools here share: the renderer of tools/listen built from this app/, with one of the experiments of app/sound/feel.h in it or none, and the places' names."""
import hashlib
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "app/build/feel"
sys.path[:0] = [str(ROOT / "tools/lab"), str(ROOT / "tools")]
from detect import FS, load  # noqa: E402, F401
from lab import KNOB, PLACE  # noqa: E402, F401

FLAGS = "-O2 -std=gnu99 -Wall -Wextra -Wno-unused-function -Wno-format-nonliteral -DPLAT_HOST -DLAB -ffp-contract=off -Ibase/include -Ibase/device".split()
OWN = [18, 24, 30, 14, 12, 0, 16, 34, 26]                            # AMOUNT as each place comes: app/vibes.h


def compile_(move, touch, app=ROOT / "app", name=None):
    """-> render, with those two. (0, 0) is the ordinary instrument, and has nothing of either in it"""
    OUT.mkdir(parents=True, exist_ok=True)
    to = OUT / (name or f"render-{move}{touch}")
    what = [f"-DFEEL_MOVE={move}", f"-DFEEL_TOUCH={touch}"] if move or touch else []
    cmd = [os.environ.get("CC", "cc"), *FLAGS, *what, f"-I{app}", "-o", to, "tools/listen/render.c", app / "sound/sound.c", app / "save/creation.c", app / "music/music.c", "-lm"]
    was, now = to.with_suffix(".from"), hashlib.sha256(repr(cmd).encode())
    for f in sorted([*app.glob("*.h"), *(f for d in ("sound", "music", "save") for f in (app / d).glob("*.[ch]")), *(ROOT / "tools/listen").glob("*.[ch]")]):
        now.update(f.read_bytes())
    if to.exists() and was.exists() and was.read_text() == now.hexdigest():
        return to                                                    # (the very same sources: it is there already)
    subprocess.run(cmd, cwd=ROOT, check=True)
    was.write_text(now.hexdigest())
    return to


def render(tool, wav, own_amount=False, **a):
    if own_amount:                                                   # (dry=1 puts AMOUNT at nothing: back to where the place has it)
        a["say"] = a["say"].replace("OWN", str(OWN[a["vibe"]] / 100))
    subprocess.run([tool, f"out={wav}", "bits=24", *(f"{k}={v}" for k, v in a.items())], check=True, capture_output=True)
    return wav
