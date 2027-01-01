#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The experiments of app/trial.h (docs/character-and-performance/README.md). Four questions:
    is the ordinary build still 1.9.0-beta1's instrument     tools/lab/steady.py: the whole simulator, every sample and MIDI message. Needs the tag (without it, it says so)
    is a trial the ordinary one wherever it isn't used       with nothing in time, or nothing held; and every place but the three that have a candidate sound
    are CHOP and SNAG safe, and do they give the band back   tests/punch_test.c
    does a trial say what it is, and is any of it in a save  the finalist's simulator, on its screen and over USB
    python3 tests/trial_test.py          about a minute. Needs ./build.sh --host"""
import concurrent.futures as cf
import os
import re
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "app/build/trial/test"
sys.path[:0] = [str(ROOT / "tests"), str(ROOT / "tools/trial")]
import share_test as Z  # noqa: E402

CC = [os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", "-ffp-contract=off", "-Ibase/include", "-Ibase/device", "-Iapp"]
BEFORE = "v1.9.0-beta1"
CANDIDATES = {0: "BIG ROOM", 4: "3 AM", 8: "UNDER THE SOFA"}
P, S, BLOOM, PUMP = 1, 2, 4, 8
bad = 0


def check(what, ok, more=""):
    global bad
    print(f"  {what}" if ok else f"FAIL {what}: {more}")
    bad += not ok


def compile_(src, to, *flags):
    subprocess.run([*CC, *flags, "-o", OUT / to, src, "app/music/music.c", "app/save/creation.c", "-lm"], cwd=ROOT, check=True)


def run(tool, *args):
    r = subprocess.run([OUT / tool, *map(str, args)], capture_output=True, text=True)
    return r.returncode, r.stdout


def notes(worlds, v):
    """what somebody else's synth would be told in 40 s of that place, as sound: tools/listen/render.c plain=1, which hears only the MIDI that goes out"""
    to = OUT / f"notes-w{worlds}-{v}.wav"
    subprocess.run([OUT / f"render-w{worlds}", f"out={to}", f"vibe={v}", "seed=16001", "secs=40", "plain=1", "do=4:key:5,6:catch:1"], check=True, capture_output=True)
    return to.read_bytes()


def steady():
    if subprocess.run(["git", "-C", str(ROOT), "rev-parse", "-q", "--verify", BEFORE + "^{commit}"], capture_output=True).returncode:
        return None
    r = subprocess.run([sys.executable, ROOT / "tools/lab/steady.py", BEFORE, "now@TRIAL_WORLDS=0,TRIAL_PUNCH=0,TRIAL_PERFORM=0,TRIAL_GROOVE=0", "--let-go"], capture_output=True, text=True)
    return r.returncode, r.stdout + r.stderr


def finalist():
    """the finalist's whole simulator: its screen, its cards, what it tells a computer, and what is in a file while a hand is on CHOP and SNAG"""
    r = subprocess.run([sys.executable, ROOT / "tools/trial/build.py", "finalist", "--host"], capture_output=True, text=True)
    if r.returncode:
        return [("the finalist's simulator builds", False, r.stdout[-2000:] + r.stderr[-2000:])]
    host = ROOT / "app/build/trial/host/finalist/app/build/host/zoomies_host"
    got = []
    for f in sorted((ROOT / "tools/trial").glob("*.txt")):
        d = OUT / ("shots-" + f.stem)
        d.mkdir(parents=True, exist_ok=True)
        s = subprocess.run([host, f, d], capture_output=True, text=True)
        said = [x for x in (s.stdout + s.stderr).splitlines() if x.startswith("FAIL") or "unknown" in x]
        got.append((f"{f.name}, in the finalist's simulator", not s.returncode and not said and "simulated" in s.stdout + s.stderr, said[:6] or s.stdout[-500:]))
    Z.HOST, Z.OUT = host, OUT / "usb"
    Z.buttons()
    z = Z.Zoomies("finalist")
    hello = z.c.hello()
    got.append(("it says what it is when a computer asks", hello.get("app_version") == "TRIAL finalist" and hello.get("extras", {}).get("trial") == "finalist"
                and hello["extras"].get("worlds") == "7" and hello["extras"].get("punch") == "1" and len(hello["extras"].get("commit", "")) >= 7, hello))
    z.wait(3000)
    z.button("SEQ")                      # (caught: the tune stays as it is, so whatever differs is the hand)
    z.wait(5000)
    was = z.c.read(0)
    for _ in range(3):                   # (PAWS ON, and the third: in time)
        z.button("FX")
    for n in (11, 15):
        z.link.cmd(f"key {Z.WHITE[n]} 100")
    z.wait(1500)
    on = z.get("lean2"), z.get("lean3")
    held = z.c.read(0)
    z.c.write(4, held)
    boxed = z.c.read(4)
    for n in (11, 15):
        z.link.cmd(f"key {Z.WHITE[n]} 0")
    z.wait(3000)
    got += [("CHOP and SNAG are both on while the creation is read", min(on) > 90 and z.get("intime") == 1, on), ("the file is the knobs' creation, to the byte", Z.still(held) == Z.still(was), ""),
            ("a box packed meanwhile too", Z.still(boxed) == Z.still(was), ""), ("and after it", Z.still(z.c.read(0)) == Z.still(was) and z.get("lean2") == z.get("lean3") == 0, "")]
    z.link.close()
    return got


def main():
    OUT.mkdir(parents=True, exist_ok=True)
    with cf.ThreadPoolExecutor(4) as ex:
        for t in [ex.submit(compile_, "tests/punch_test.c", "punch", "-DTRIAL_PUNCH=1"), ex.submit(compile_, "tests/timed_test.c", "sum", "-DTRIAL_WORLDS=0", "-DTRIAL_PUNCH=0"), ex.submit(compile_, "tests/timed_test.c", "sum_punch", "-DTRIAL_WORLDS=0", "-DTRIAL_PUNCH=1"),
                  ex.submit(compile_, "tests/timed_test.c", "sum_worlds", "-DTRIAL_WORLDS=7", "-DTRIAL_PUNCH=0"),
                  *(ex.submit(subprocess.run, [*CC, "-Wno-format-nonliteral", f"-DTRIAL_WORLDS={w}", "-o", OUT / f"render-w{w}", "tools/listen/render.c", "app/sound/sound.c", "app/save/creation.c", "app/music/music.c", "-lm"],
                              cwd=ROOT, check=True) for w in (0, 7))]:
            t.result()
    h = (ROOT / "app/trial.h").read_text()
    check("in app/ both are what was chosen: the four places' new sounds, and CHOP and SNAG; and the room and the ending (tests/perform_test.py), on since 1.12.0-beta1; and borrow my groove with the tune's answer only (tests/groove_test.py)",
          re.findall(r"^#define (TRIAL_\w+) (\d+)$", h, re.M) == [("TRIAL_WORLDS", "15"), ("TRIAL_PUNCH", "1"), ("TRIAL_PERFORM", "1"), ("TRIAL_GROOVE", "1")])
    with cf.ThreadPoolExecutor(max((os.cpu_count() or 4) * 3 // 4, 2)) as ex:
        same = ex.submit(steady)
        whole = ex.submit(finalist)
        parts = [ex.submit(run, "punch", *a) for a in [("rest",)] + [("place", v) for v in range(9)]]
        # a trial with CHOP and SNAG in it, where they aren't asked for: (what is held, which are in time), against the ordinary one with the same hands
        unused = [(v, keys, mask, ex.submit(run, "sum", "sum", v, keys, mask & 3), ex.submit(run, "sum_punch", "sum", v, keys, mask)) for v in range(9) for keys, mask in ((15, 0), (0, 15), (P | S, 15), (BLOOM | PUMP, 3))]
        used = ex.submit(run, "sum", "sum", 0, BLOOM | PUMP, 3), ex.submit(run, "sum_punch", "sum", 0, BLOOM | PUMP, 15)
        places = [(v, ex.submit(run, "sum", "sum", v, 0, 0), ex.submit(run, "sum_worlds", "sum", v, 0, 0)) for v in range(9)]
        for p in parts:
            code, said = p.result()
            print(said, end="")
            check("tests/punch_test.c", not code, "see above")
        wrong = [(v, keys, mask) for v, keys, mask, a, b in unused if a.result() != b.result() or a.result()[0]]
        check(f"a build with CHOP and SNAG in it is the ordinary one, sample for sample, in {len(unused) - len(wrong)} of {len(unused)}: nothing in time with all four held; nothing held; PULSE and SWELL held; "
              "BLOOM and PUMP held with only the first two in time", not wrong, wrong)
        check("and with a hand on CHOP and SNAG it is not: this comparison sees something", used[0].result() != used[1].result())
        differ = sorted(v for v, a, b in places if a.result() != b.result())
        check(f"a build with the candidate sounds differs in {', '.join(CANDIDATES.values())} and in no other place", differ == sorted(CANDIDATES) and not any(a.result()[0] for _, a, _ in places), differ)
        tunes = [(v, ex.submit(notes, 0, v), ex.submit(notes, 7, v)) for v in CANDIDATES]
        other = [CANDIDATES[v] for v, a, b in tunes if a.result() != b.result() or len(a.result()) < 1000000]
        check("and in those three the music is the same to the note: what goes out over MIDI, 40 s of each with a key thrown and the tune caught", not other, other)
        for what, ok, more in whole.result():
            check(what, ok, more)
        got = same.result()
        if got is None:
            print(f"  no {BEFORE} in this checkout: whether the build with both numbers at 0 is still that instrument has not been asked")
        else:
            print("".join(f"    {x}\n" for x in got[1].splitlines()), end="")
            check(f"with all three numbers of app/trial.h at 0 it is {BEFORE}'s instrument: the whole simulator, every sample and MIDI message", not got[0], "see above")
    return bad != 0


if __name__ == "__main__":
    sys.exit(main())
