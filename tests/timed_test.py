#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PAWS ON in time (docs/contracts/performance.md). app/tests/intime.txt has the panel. Three questions:
    is it in time, and is it safe        tests/timed_test.c
    is the rest as it was                with nothing in time, or nothing of it held, against 1.7.2-beta1: every sample and MIDI message. (With app/sound/feel.h's two at 0: what came after it changed the sound on purpose)
    is any of it in a save or a file     the same creation read over USB, with and without a hand on it
    python3 tests/timed_test.py          half a minute. Needs ./build.sh --host, and for the second question the tag v1.7.2-beta1 (without it, it says so)"""
import concurrent.futures as cf
import io
import os
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/timed"
sys.path.insert(0, str(ROOT / "tests"))
import share_test as Z  # noqa: E402

CC = [os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device"]
P, S, BLOOM, PUMP = 1, 2, 4, 8
BEFORE = "v1.7.2-beta1"                   # the last one without it


def compile_(app, to, *flags):
    subprocess.run([*CC, *flags, f"-I{app}", "-o", to, "tests/timed_test.c", f"{app}/music/music.c", f"{app}/save/creation.c", "-lm"], cwd=ROOT, check=True)


def run(tool, *args):
    r = subprocess.run([OUT / tool, *map(str, args)], capture_output=True, text=True)
    return r.returncode, r.stdout


def before():
    """1.7.2-beta1's app/, if this checkout has it"""
    got = subprocess.run(["git", "-C", str(ROOT), "archive", BEFORE, "app"], capture_output=True)
    if got.returncode:
        return None
    to = OUT / "before"
    shutil.rmtree(to, ignore_errors=True)
    with tarfile.open(fileobj=io.BytesIO(got.stdout)) as t:
        t.extractall(to, filter="data")
    return to / "app"


def files():
    """read over USB before a hand is on it, in the middle of a swell, and after; and a box packed meanwhile"""
    z = Z.Zoomies("in-time")
    z.wait(3000)
    z.button("SEQ")                      # (caught: the tune stays as it is, so whatever differs is the hand)
    z.wait(5000)
    was = z.c.read(0)
    for _ in range(3):                   # (the third: in time)
        z.button("FX")
    for n in (3, 7):
        z.link.cmd(f"key {Z.WHITE[n]} 100")
    z.wait(1500)
    on = z.get("lean0"), z.get("lean1")
    held = z.c.read(0)
    z.c.write(4, held)
    boxed = z.c.read(4)
    for n in (3, 7):
        z.link.cmd(f"key {Z.WHITE[n]} 0")
    z.wait(4000)
    return [("both are on, in time, while it is read", min(on) > 20 and z.get("intime") == 1, on), ("the file is the knobs' creation, to the byte", Z.still(held) == Z.still(was), ""),
            ("a box packed meanwhile too", Z.still(boxed) == Z.still(was), ""), ("and after it", Z.still(z.c.read(0)) == Z.still(was) and z.get("lean0") == z.get("lean1") == 0, "")]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    was = before()
    with cf.ThreadPoolExecutor(2) as ex:
        for t in [ex.submit(compile_, ROOT / "app", OUT / "test"), ex.submit(compile_, ROOT / "app", OUT / "test_plain", "-DFEEL_MOVE=0", "-DFEEL_TOUCH=0", "-DTRIAL_WORLDS=0", "-DTRIAL_PUNCH=0")] + ([ex.submit(compile_, was, OUT / "test_released", "-DRELEASED")] if was else []):
            t.result()
    Z.buttons()
    Z.OUT = OUT / "usb"
    bad = 0
    with cf.ThreadPoolExecutor(max((os.cpu_count() or 4) * 3 // 4, 2)) as ex:
        parts = [ex.submit(run, "test", *a) for a in [("bar", i) for i in range(8)] + [("let_go",), ("rest",), ("beat",)] + [("place", v) for v in range(9)]]
        # (what is held, which are in time) against the released one with the same held
        same = [(v, keys, mask, ex.submit(run, "test_released", "sum", v, keys, 0), ex.submit(run, "test_plain", "sum", v, keys, mask))
                for v in range(9) for keys, mask in ((15, 0), (0, P | S), (BLOOM | PUMP, P | S))] if was else []
        differ = ex.submit(run, "test", "sum", 0, P, 0), ex.submit(run, "test", "sum", 0, P, P)
        usb = ex.submit(files)
        for p in parts:
            code, said = p.result()
            print(said, end="")
            bad += code != 0
        wrong = [(v, keys, mask) for v, keys, mask, a, b in same if a.result() != b.result() or a.result()[0]]
        print(f"  no {BEFORE} in this checkout: whether the rest is as it was has not been asked" if not was else f"  {BEFORE}, sample for sample, in {len(same) - len(wrong)} of {len(same)}: nothing in time with all four held; nothing held; BLOOM and PUMP held", wrong or "")
        bad += bool(wrong)
        if differ[0].result() == differ[1].result():
            print("FAIL PULSE and WOBBLE give the same sum: this comparison sees nothing")
            bad += 1
        for what, ok, more in usb.result():
            print(f"  {what}" if ok else f"FAIL {what}: {more}")
            bad += not ok
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
