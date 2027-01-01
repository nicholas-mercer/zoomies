#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How WIGGLE and TOUCH answer a hand: app/sound/feel.h (docs/movement-and-touch/README.md). Four questions:
    is the ordinary instrument the one chosen       both are 2 in app/, nothing asks for anything else; and with both at 0 no word of either is left
    does each kind do what it says                  tests/feel_test.c
    can the music or a save notice                  the code of both is the same to the byte with and without; the same creation read over USB; and written to the other kind and back
    does a trial say that it is one                 when a computer asks
    python3 tests/feel_test.py          a minute. Needs ./build.sh --host"""
import concurrent.futures as cf
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/feel/test"
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/feel")]
import build  # noqa: E402
import share_test as fm1  # noqa: E402

CC = [*os.environ.get("CC", "cc").split(), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device", "-Iapp"]
WHICH = {"before": (0, 0), "gentle": (1, 1)}         # (what the ordinary one is held against)
CHOSEN = (2, 2)


def flags(name):
    return [f"-DFEEL_{k}={v}" for k, v in zip(("MOVE", "TOUCH"), WHICH[name])] if name in WHICH else []


def inside(job):
    name, a = job
    r = subprocess.run([OUT / f"inside-{name}", str(a), str(a + 1)], capture_output=True, text=True)
    return r.returncode, r.stdout


def make(name):
    if name != "before":
        subprocess.run([*CC, *flags(name), "-o", OUT / f"inside-{name}", "tests/feel_test.c", "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True)
    if name not in WHICH:
        return
    r = subprocess.run([sys.executable, "tools/feel/build.py", name, "--host"], cwd=ROOT, capture_output=True, text=True)
    if r.returncode:
        raise SystemExit(r.stdout + r.stderr)


def code(src, *more):
    to = OUT / (Path(src).stem + "".join(more).replace("-D", "-") + ".o")
    subprocess.run([*CC, *more, "-c", "-o", to, src], cwd=ROOT, check=True)
    return to.read_bytes()


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    h, toml = (ROOT / "app/sound/feel.h").read_text(), (ROOT / "app/fm1.toml").read_text()
    fm1.check("in app/ both are what was chosen", re.findall(r"^#define (FEEL_(?:MOVE|TOUCH)) (\d)$", h, re.M) == [("FEEL_MOVE", str(CHOSEN[0])), ("FEEL_TOUCH", str(CHOSEN[1]))])
    fm1.check("and nothing asks for others", "FEEL" not in toml and "FEEL" not in (ROOT / "build.sh").read_text() and "FEEL_" not in (ROOT / "app/app.h").read_text())
    words = r"\b(feel_t|feels|at_where|room_for|moves|cut_own|lfo_2|past|shut)\b"
    pre = {n: subprocess.run([*CC, *flags(n), "-E", "-P", "app/sound/sound.c"], cwd=ROOT, capture_output=True, text=True, check=True).stdout for n in ("ordinary", "before")}
    fm1.check("with both at 0, not a line of them is in the sound", not re.search(words, pre["before"]))
    fm1.check("and all of them are in the ordinary one", len(set(re.findall(words, pre["ordinary"]))) == 9)
    for src in ("app/music/music.c", "app/save/creation.c"):
        plain = code(src)
        fm1.check(f"{Path(src).name}: the same code, to the byte, in all three", all(code(src, *flags(n)) == plain for n in WHICH))
    with cf.ThreadPoolExecutor(6) as pool:
        inside_ = ["ordinary", "gentle"]                                     # (before has nothing inside to ask)
        list(pool.map(make, ["ordinary", *WHICH]))
        for (name, a), (bad, said) in zip([(n, a) for n in inside_ for a in range(9)], pool.map(inside, [(n, a) for n in inside_ for a in range(9)])):
            fm1.check(f"{name}, place {a}", not bad, said)
    fm1.buttons()
    fm1.OUT = OUT
    plain = fm1.Zoomies("plain")
    they = {}
    for name in WHICH:
        fm1.HOST = ROOT / f"app/build/feel/host/{name}/app/build/host/zoomies_host"
        they[name] = fm1.Zoomies(name)
    kept = {}
    for name, z in {"plain": plain, **they}.items():
        z.wait(3000)
        z.white(3)
        z.wait(3000)
        kept[name] = z.c.read(0)
    fm1.check("the same creation, byte for byte, in all three", len(set(kept.values())) == 1)
    extra = plain.c.hello()
    fm1.check("the ordinary one says nothing of a trial", extra["extras"] == {"sound": "1", "groove": "1"} and "TRIAL" not in extra["app_version"], extra)
    for name, z in they.items():
        said = z.c.hello()
        fm1.check(f"{name} says it is one, and whose", said["app_version"] == f"TRIAL {name}" and said["extras"].get("feel") == name and said["extras"].get("commit") and said["name"] == "ZOOMIES", said)
        fm1.check(f"{name} has the same numbers to ask for", [p["name"] for p in z.c.params()] == [p["name"] for p in plain.c.params()])
        z.c.write(3, kept["plain"])      # a box from the ordinary one, opened by nobody, read back
        box = z.c.read(3)
        plain.c.write(4, box)            # .. and home again
        fm1.check(f"to {name} and back: the same box", box == z.c.read(3) and plain.c.read(4) == box and box[-64:] == kept["plain"][-64:], (len(box), len(kept["plain"])))
    for z in (plain, *they.values()):
        z.link.close()
    print(f"feel: {fm1.fails} FAILED" if fm1.fails else "feel: the ordinary instrument is the one chosen, and the others say what they are")
    return fm1.fails != 0


if __name__ == "__main__":
    sys.exit(main())
