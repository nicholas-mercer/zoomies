#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Borrow my groove (docs/borrow-my-groove/CONTRACT.md): PAWS ON's fourth face, on in the ordinary build (app/trial.h's TRIAL_GROOVE is 1: whoever has the tune answers).
The audition's build (2) has the low pattern's way as well. Five questions:
    does the music do what it says                          tests/groove_test.c at 2, the real play.h and sound.c and every MIDI message they send; and its `one` at 1:
                                                            the ordinary build has the tune's way and no other, whatever it is asked
    without it, is it still the released instrument         TRIAL_GROOVE 0 against 1.12.0-beta1: tools/lab/steady.py, the whole simulator, but for the note-offs that no
                                                            longer wait for PLAY (tests/stopped_test.c), each of which is printed; and tools/listen/render.c, every sample
    with it, is it that instrument until it is entered      the same renders with it built in (1, and 2) and never asked for: every sample and everything the sound and
                                                            the MIDI were asked. And the whole simulator with it against without: only the scripts that go round to the
                                                            fourth face differ, and those are named here
    and once it is                                          it is not: the comparison sees something
    the face itself                                         app/tests/groove.txt, with the other scripts (tests/run_tests.sh)
Nothing of it is in a phrase_t, which is all a save has of the music, so there is no file to compare: tests/groove_test.c holds the phrase itself, step for step.
    python3 tests/groove_test.py        a few minutes. Needs ./build.sh --host, and for the second question the tag v1.12.0-beta1 (without it, it says so)"""
import concurrent.futures as cf
import io
import os
import shutil
import subprocess
import sys
import tarfile
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/groove/test"
CC = [os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device"]
BEFORE = "v1.12.0-beta1"
HANDS = "do=2:key:5,2.2:key:5,2.45:key:7,3:call:1,4:catch:1,4.3:key:9,5:drop,7:zoom:80,8:catch:0,9:call:1,10:key:9,10.19:key:9,10.5:key:9,12:room:2,14:room:0,20:finish:1"
TAPS = "do=2:groove:1,3:key:4,3.19:key:4,3.31:key:4,3.5:key:4,3.69:key:4,3.875:key:4,13:groove:2,14:key:6,14.25:key:6,14.5:key:6"
bad = 0


def check(what, ok, more=""):
    global bad
    print(f"  {what}" if ok else f"FAIL {what}: {more}")
    bad += not ok


def before():
    """the released app/, if this checkout has the tag"""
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
    """45 s of that place: every sample, and everything the sound and the MIDI were asked, to the frame"""
    name = f"{tool}-{v}-{plain}-{abs(hash(hands))}"
    wav, log = OUT / f"{name}.wav", OUT / f"{name}.csv"
    subprocess.run([OUT / tool, f"out={wav}", f"log={log}", f"vibe={v}", "seed=17001", "secs=45", "bits=24", f"plain={plain}", hands], check=True, capture_output=True)
    got = wav.read_bytes(), log.read_bytes()
    wav.unlink(), log.unlink()
    return got


# the scripts in which a hand goes round to PAWS ON's fourth face, or on past it: with the face there they are other scripts, and nothing else may differ
ROUND = {"groove", "intime", "paws"}


def steady(a, b, to, *more):
    r = subprocess.run([sys.executable, ROOT / "tools/lab/steady.py", a, b, "--out", OUT / to, *more], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    was = before()
    with cf.ThreadPoolExecutor(4) as ex:
        for t in [ex.submit(subprocess.run, [*CC, "-DTRIAL_GROOVE=2", "-Iapp", "-o", OUT / "groove", "tests/groove_test.c", "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True),
                  ex.submit(subprocess.run, [*CC, "-Iapp", "-o", OUT / "groove1", "tests/groove_test.c", "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True),
                  ex.submit(renderer, "app", "off", "-DTRIAL_GROOVE=0"), ex.submit(renderer, "app", "now"), ex.submit(renderer, "app", "with", "-DTRIAL_GROOVE=2"),
                  *([ex.submit(renderer, was, "released")] if was else [])]:
            t.result()
    h = (ROOT / "app/trial.h").read_text()
    check("in app/ it is on, with the tune's answer and no other: TRIAL_GROOVE 1", "#define TRIAL_GROOVE 1\n" in h and "#define TRIAL_GROOVE 0" not in h and "#define TRIAL_GROOVE 2" not in h)
    with cf.ThreadPoolExecutor(max((os.cpu_count() or 4) * 3 // 4, 2)) as ex:
        same = ex.submit(steady, BEFORE, "now@TRIAL_GROOVE=0", "steady", "--let-go") if was else None
        face = ex.submit(steady, "now@TRIAL_GROOVE=0", "now", "steady-face")
        parts = [ex.submit(subprocess.run, [OUT / "groove", *a], capture_output=True, text=True) for a in [("rest",), ("cost",)] + [("place", str(v)) for v in range(9)]]
        parts.append(ex.submit(subprocess.run, [OUT / "groove1", "one"], capture_output=True, text=True))
        off = [ex.submit(heard, "off", v, HANDS, p) for v in range(9) for p in (0, 1)]
        now = [(v, p, ex.submit(heard, "now", v, HANDS, p)) for v in range(9) for p in (0, 1)]
        released = [ex.submit(heard, "released", v, HANDS, p) for v in range(9) for p in (0, 1)] if was else []
        unused = [ex.submit(heard, "with", v, HANDS, p) for v in range(9) for p in (0, 1)]
        used = [ex.submit(heard, "with", v, TAPS, 0) for v in (7, 6, 8)], [ex.submit(heard, "off", v, TAPS, 0) for v in (7, 6, 8)]
        for p in parts:
            r = p.result()
            print(r.stdout, end="")
            check("tests/groove_test.c", not r.returncode, "see above")
        if was:
            wrong = [(v, p) for (v, p, _), a, b in zip(now, off, released) if a.result() != b.result() or len(a.result()[0]) < 1000000]
            check(f"without it, it is {BEFORE}: every sample, and everything the sound and the MIDI were asked, 45 s of each place with keys thrown, a cat sent to bed, the tune caught and let go, a drop, "
                  f"ZOOMIES turned, the room and a finish, in {len(now) - len(wrong)} of {len(now)}", not wrong, wrong)
        else:
            print(f"  no {BEFORE} in this checkout: whether the ordinary build is still that instrument has not been asked")
        wrong = [(v, p, w) for (v, p, a), b, c in zip(now, unused, off) for w, x in (("as it is", a), ("the audition's", b)) if x.result() != c.result()]
        check(f"with it built in and never entered, as it is and in the audition's build, it is that instrument too, the same way, in {2 * len(now) - len(wrong)} of {2 * len(now)}", not wrong, wrong)
        check("and asked for, it is not: this comparison sees something. (A build without it does not know the word, and plays on)", all(a.result() != b.result() for a, b in zip(*used)))
        got = face.result()
        differ = {line.split(":")[0].strip() for line in got[1].splitlines() if line.startswith("  ") and ("differs" in line or "nothing was played" in line)}
        print("".join(f"    {x}\n" for x in got[1].splitlines()), end="")
        check(f"the whole simulator with the face against without it: every script in which no hand goes round to it is the same, every sample and MIDI message; "
              f"those that do ({', '.join(sorted(differ)) or 'none'}) are other scripts now", differ <= ROUND and "groove" in differ, sorted(differ - ROUND))
        if same:
            got = same.result()
            print("".join(f"    {x}\n" for x in got[1].splitlines()), end="")
            check(f"without it, it is {BEFORE}'s instrument: the whole simulator, every sample, and every MIDI message but the note-offs that no longer wait for PLAY", not got[0], "see above")
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
