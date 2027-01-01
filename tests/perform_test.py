#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The room and the ending, the experiment of app/trial.h's TRIAL_PERFORM (docs/little-performance/README.md). Four questions:
    does it do what it says                                 tests/perform_test.c: the real play.h and sound.c, and every MIDI message they send
    is the ordinary build still 1.11.0-beta1's instrument   tools/lab/steady.py, the whole simulator; and tools/listen/render.c, every sample and everything the sound was asked
    is the experiment the ordinary one until it is asked    the same renders, with it built in and never asked for; and not the same once it is
    does it say what it is, and is any of it in a save      its simulator (tools/perform/band.txt), on its screen and over USB
    python3 tests/perform_test.py        about a minute. Needs ./build.sh --host, and for the second question the tag v1.11.0-beta1 (without it, it says so)"""
import concurrent.futures as cf
import io
import os
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/perform/test"
sys.path[:0] = [str(ROOT / "tests")]
import share_test as Z  # noqa: E402

CC = [os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device"]
BEFORE = "v1.11.0-beta1"
HANDS = "do=2:key:5,3:call:1,4:catch:1,5:drop,7:zoom:80,9:call:1,10:key:9"          # a key thrown, Zed to bed and up again, the tune caught, a drop, ZOOMIES turned
ROOMS = "do=2:key:5,3:room:2,5:room:0,6:room:4,8:room:0,11:finish:1"
bad = 0


def check(what, ok, more=""):
    global bad
    print(f"  {what}" if ok else f"FAIL {what}: {more}")
    bad += not ok


def before():
    """1.11.0-beta1's app/, if this checkout has the tag"""
    got = subprocess.run(["git", "-C", str(ROOT), "archive", BEFORE, "app"], capture_output=True)
    if got.returncode:
        return None
    to = OUT / "before"
    shutil.rmtree(to, ignore_errors=True)
    with tarfile.open(fileobj=io.BytesIO(got.stdout)) as t:
        t.extractall(to, filter="data")
    return to / "app"


def renderer(app, to, *flags):
    subprocess.run([*CC, "-Wno-format-nonliteral", "-DLAB", *flags, f"-I{app}", "-o", OUT / to, "tools/listen/render.c", f"{app}/sound/sound.c", f"{app}/save/creation.c", f"{app}/music/music.c", "-lm"], cwd=ROOT, check=True)


def heard(tool, v, hands, plain=0):
    """24 bars or so of that place: every sample, and everything the sound and the MIDI were asked, to the frame"""
    wav, log = OUT / f"{tool}-{v}-{plain}-{abs(hash(hands))}.wav", OUT / f"{tool}-{v}-{plain}-{abs(hash(hands))}.csv"
    subprocess.run([OUT / tool, f"out={wav}", f"log={log}", f"vibe={v}", "seed=17001", "secs=45", "bits=24", f"plain={plain}", hands], check=True, capture_output=True)
    got = wav.read_bytes(), log.read_bytes()
    wav.unlink(), log.unlink()
    return got


def steady():
    r = subprocess.run([sys.executable, ROOT / "tools/lab/steady.py", BEFORE, "now", "--out", OUT / "steady"], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def simulator():
    """the experiment's whole simulator: its screen, what it tells a computer, and what is in a file while the room is held"""
    r = subprocess.run([sys.executable, ROOT / "tools/trial/build.py", "perform", "--host"], capture_output=True, text=True)
    if r.returncode:
        return [("the experiment's simulator builds", False, r.stdout[-2000:] + r.stderr[-2000:])]
    host = ROOT / "app/build/trial/host/perform/app/build/host/zoomies_host"
    got = []
    for f in sorted((ROOT / "tools/perform").glob("*.txt")):
        d = OUT / ("shots-" + f.stem)
        d.mkdir(parents=True, exist_ok=True)
        s = subprocess.run([host, f, d], capture_output=True, text=True)
        said = [x for x in (s.stdout + s.stderr).splitlines() if x.startswith("FAIL") or "unknown" in x]
        got.append((f"{f.name}, in the experiment's simulator: the third face of PAWS ON, the room tapped on, kept through HOME and yarn, and tapped off, the ending armed, called off and played, PLAY at once, the two controllers",
                    not s.returncode and not said and "simulated" in s.stdout + s.stderr, said[:6] or s.stdout[-500:]))
    Z.HOST, Z.OUT = host, OUT / "usb"
    Z.buttons()
    z = Z.Zoomies("perform")
    hello = z.c.hello()
    got.append(("it says what it is when a computer asks", hello.get("app_version") == "TRIAL perform" and hello.get("extras", {}).get("trial") == "perform" and hello["extras"].get("perform") == "1"
                and len(hello["extras"].get("commit", "")) >= 7, hello))
    z.wait(3000)
    z.button("SEQ")                      # (caught: the tune stays as it is, so whatever differs is the hand)
    z.wait(5000)
    was = z.c.read(0)
    for _ in range(4):                   # (PAWS ON, and its third face)
        z.button("FX")
    z.link.cmd(f"key {Z.WHITE[2]} 100")
    z.wait(100)
    z.link.cmd(f"key {Z.WHITE[2]} 0")    # (a tap: it stays)
    z.wait(1500)
    on = z.get("room"), z.get("waits")
    held = z.c.read(0)
    z.c.write(4, held)
    boxed = z.c.read(4)
    z.link.cmd(f"key {Z.WHITE[2]} 100")  # (the same key again: everybody back)
    z.wait(100)
    z.link.cmd(f"key {Z.WHITE[2]} 0")
    z.wait(6000)
    got += [("the room is three deep and somebody waits while the creation is read", on[0] == 3 and on[1] > 0 and z.get("intime") == 2, on), ("the file is the knobs' creation, to the byte", Z.still(held) == Z.still(was), ""),
            ("a box packed meanwhile too", Z.still(boxed) == Z.still(was), ""), ("and after it, with everybody back", Z.still(z.c.read(0)) == Z.still(was) and z.get("room") == z.get("waits") == 0, "")]
    z.link.close()
    return got


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    was = before()
    with cf.ThreadPoolExecutor(4) as ex:
        for t in [ex.submit(subprocess.run, [*CC, "-DTRIAL_PERFORM=1", "-Iapp", "-o", OUT / "perform", "tests/perform_test.c", "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True),
                  ex.submit(renderer, "app", "now"), ex.submit(renderer, "app", "with", "-DTRIAL_PERFORM=1"), *([ex.submit(renderer, was, "released")] if was else [])]:
            t.result()
    h = (ROOT / "app/trial.h").read_text()
    check("in app/ it is off: an ordinary build has none of it", "#define TRIAL_PERFORM 0\n" in h and "#define TRIAL_PERFORM 1" not in h)
    with cf.ThreadPoolExecutor(max((os.cpu_count() or 4) * 3 // 4, 2)) as ex:
        same = ex.submit(steady) if was else None
        whole = ex.submit(simulator)
        parts = [ex.submit(subprocess.run, [OUT / "perform", *a], capture_output=True, text=True) for a in [("rest",), ("cost",)] + [("place", str(v)) for v in range(9)]]
        now = [(v, p, ex.submit(heard, "now", v, HANDS, p)) for v in range(9) for p in (0, 1)]
        released = [ex.submit(heard, "released", v, HANDS, p) for v in range(9) for p in (0, 1)] if was else []
        unused = [ex.submit(heard, "with", v, HANDS, p) for v in range(9) for p in (0, 1)]
        used = [ex.submit(heard, "with", v, ROOMS, 0) for v in (0, 6, 8)], [ex.submit(heard, "now", v, ROOMS, 0) for v in (0, 6, 8)]
        for p in parts:
            r = p.result()
            print(r.stdout, end="")
            check("tests/perform_test.c", not r.returncode, "see above")
        if was:
            wrong = [(v, p) for (v, p, a), b in zip(now, released) if a.result() != b.result() or len(a.result()[0]) < 1000000]
            check(f"the ordinary build is {BEFORE}: every sample, and everything the sound and the MIDI were asked, 45 s of each place with a key thrown, a cat sent to bed, the tune caught, a drop and ZOOMIES turned, "
                  f"in {len(now) - len(wrong)} of {len(now)}", not wrong, wrong)
        else:
            print(f"  no {BEFORE} in this checkout: whether the ordinary build is still that instrument has not been asked")
        wrong = [(v, p) for (v, p, a), b in zip(now, unused) if a.result() != b.result()]
        check(f"with the experiment built in and never asked for, it is the ordinary build, the same way, in {len(now) - len(wrong)} of {len(now)}", not wrong, wrong)
        check("and asked for, it is not: this comparison sees something. (The ordinary build does not know the two words, and plays on)", all(a.result() != b.result() for a, b in zip(*used)))
        for what, ok, more in whole.result():
            check(what, ok, more)
        if same:
            got = same.result()
            print("".join(f"    {x}\n" for x in got[1].splitlines()), end="")
            check(f"the ordinary build is {BEFORE}'s instrument: the whole simulator, every sample and MIDI message", not got[0], "see above")
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
