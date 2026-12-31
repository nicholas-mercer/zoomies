#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The experiment in tools/timed (docs/paws-in-time/README.md). Four questions:
    is it in time, and is it safe        tests/timed_test.c, against the copy with the experiment in it
    is it the released instrument        the copy with nothing in time, or with nothing of it held, against app/ as it is: every sample and MIDI message
    does the panel let go of it          tests/timed_app.txt, in the simulator
    is any of it in a save or a file     the same creation read over USB, with and without a hand on it
    python3 tests/timed_test.py          half a minute"""
import concurrent.futures as cf
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/timed"
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/timed")]
import build  # noqa: E402
import share_test as Z  # noqa: E402

CC = [os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device"]
P, S, BLOOM, PUMP = 1, 2, 4, 8


def compile_(app, to, *flags):
    subprocess.run([*CC, *flags, f"-I{app}", "-o", to, "tests/timed_test.c", f"{app}/music/music.c", f"{app}/save/creation.c", "-lm"], cwd=ROOT, check=True)


def run(tool, *args):
    r = subprocess.run([OUT / tool, *map(str, args)], capture_output=True, text=True)
    return r.returncode, r.stdout


def panel():
    to = OUT / "shots"
    to.mkdir(exist_ok=True)
    r = subprocess.run([OUT / "app/build/host/zoomies_host", ROOT / "tests/timed_app.txt", to], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def files():
    """read over USB before a hand is on it, in the middle of a swell, and after; and a box packed meanwhile"""
    z = Z.Zoomies("in-time")
    z.wait(3000)
    z.button("SEQ")                      # (caught: the tune stays as it is, so whatever differs is the hand)
    z.wait(5000)
    was = z.c.read(0)
    z.button("FX")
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
    return [("both are on while it is read", min(on) > 20, on), ("the file is the knobs' creation, to the byte", Z.still(held) == Z.still(was), ""),
            ("a box packed meanwhile too", Z.still(boxed) == Z.still(was), ""), ("and after it", Z.still(z.c.read(0)) == Z.still(was) and z.get("lean0") == z.get("lean1") == 0, "")]


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    build.copy(OUT / "app")
    with cf.ThreadPoolExecutor(3) as ex:
        todo = [ex.submit(compile_, OUT / "app", OUT / "test"), ex.submit(compile_, ROOT / "app", OUT / "test_released", "-DRELEASED"),
                ex.submit(subprocess.run, [sys.executable, ROOT / "base/tools/build.py", OUT / "app", "--host"], check=True, capture_output=True)]
        for t in todo:
            t.result()
    Z.buttons()
    Z.HOST, Z.OUT = OUT / "app/build/host/zoomies_host", OUT / "usb"
    bad = 0
    with cf.ThreadPoolExecutor(max((os.cpu_count() or 4) * 3 // 4, 2)) as ex:
        parts = [ex.submit(run, "test", *a) for a in [("bar", i) for i in range(8)] + [("let_go",), ("rest",), ("beat",)] + [("place", v) for v in range(9)]]
        # (what is held, which are in time) against the released one with the same held
        same = [(v, keys, mask, ex.submit(run, "test_released", "sum", v, keys, 0), ex.submit(run, "test", "sum", v, keys, mask))
                for v in range(9) for keys, mask in ((15, 0), (0, P | S), (BLOOM | PUMP, P | S))]
        differ = ex.submit(run, "test_released", "sum", 0, P, 0), ex.submit(run, "test", "sum", 0, P, P)
        app, usb = ex.submit(panel), ex.submit(files)
        for p in parts:
            code, said = p.result()
            print(said, end="")
            bad += code != 0
        wrong = [(v, keys, mask) for v, keys, mask, a, b in same if a.result() != b.result() or a.result()[0]]
        print(f"  the released instrument, sample for sample, in {len(same) - len(wrong)} of {len(same)}: nothing in time with all four held; nothing held; BLOOM and PUMP held", wrong or "")
        bad += bool(wrong)
        if differ[0].result() == differ[1].result():
            print("FAIL PULSE and WOBBLE give the same sum: this comparison sees nothing")
            bad += 1
        code, said = app.result()
        print("  the panel: every way out lets go of it" if not code else "FAIL the panel\n" + said)
        bad += code != 0
        for what, ok, more in usb.result():
            print(f"  {what}" if ok else f"FAIL {what}: {more}")
            bad += not ok
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
