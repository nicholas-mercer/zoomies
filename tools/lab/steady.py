#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Is it the same instrument? Two builds in the whole simulator, played by the same hands (app/tests/*.txt), every sample and every MIDI message held against each
other, with the load they are told about held still.

    python3 tools/lab/steady.py v1.6.0-beta1 now             two commits, or "now" for the files as they are. Under a minute
    python3 tools/lab/steady.py now now --load clock         the same build against itself, told the computer's own load, as the simulator usually does

Why held still: when a block takes over 88% of its time, app/load.h plays a note fewer for a while. The simulator reads that off this computer's clock, so the same build
can differ from itself because the computer was busy. That is a question about time. This one is about notes and samples, so it needs a load that doesn't move: 30, and then
95 from the fifth second to the tenth of every half minute, so that the guard is at work too, and is held against itself. --load 30 or 95@5-10/30 or clock.

--let-go: the first build is from before notes were let go while the band naps (tests/stopped_test.c: every release up to 1.12.0-beta1 held a key's note that was pressed
then until PLAY was pressed again). Then one difference is allowed, and each is printed: a note-off that comes sooner in the second build, everything else about it the
same, with every other message in its place. A note-off that comes later, is missing or is new, or any other message that moved, is still a difference.

Each build is a copy of app/ with two lines changed: what load.h is told, and a check sum of what app_render hands over. Nothing here says how fast anything is."""
import argparse
import io
import os
import re
import shutil
import subprocess
import sys
import tarfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
OUT = ROOT / "app/build/steady"
LOADS = ("30", "95@5-10/30")
TAIL = '''
/* tools/lab/steady.py: a check sum of every second that was handed over, and how many notes there could be at once */
#include <stdio.h>
void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)
{
    static FILE *f;
    static uint64_t sum = 14695981039346656037ull;
    static uint32_t blocks;
    uint32_t i;
    if (!f && getenv("STEADY_OUT"))
        f = fopen(getenv("STEADY_OUT"), "w");
    steady_blocks = blocks;
    steady_render(lr, n, master_q12);
    for (i = 0; i < 2u * n; i++)
        sum = (sum ^ (uint32_t)lr[i]) * 1099511628211ull;
    if (f && ++blocks % 172u == 0u)
        fprintf(f, "%016llx %u\\n", (unsigned long long)sum, (unsigned)load.notes);
}
'''
LOAD = '''
#include <stdlib.h>
static uint32_t steady_blocks;
static uint32_t steady_load(void)        /* STEADY_LOAD: N, or N@FROM-TO/EVERY in seconds and 30 the rest of the time, or none: the clock's */
{
    static int n = -2, a, b, every;
    if (n == -2) {
        const char *s = getenv("STEADY_LOAD");
        n = -1;
        if (s && sscanf(s, "%d@%d-%d/%d", &n, &a, &b, &every) != 4)
            every = 0;
    }
    if (n < 0)
        return plat_cpu_pct();
    if (every) {
        int s = (int)(steady_blocks / 172u) % every;
        return s >= a && s < b ? (uint32_t)n : 30u;
    }
    return (uint32_t)n;
}
'''


def swap(f, what, to):
    s = f.read_text()
    if s.count(what) != 1:
        raise SystemExit(f"{f}: {what!r} is not there once")
    f.write_text(s.replace(what, to))


def build(what, k):
    """-> its simulator"""
    at = OUT / f"{k}-{re.sub(r'[^A-Za-z0-9.-]', '_', what)}"
    shutil.rmtree(at, ignore_errors=True)
    if what.split("@")[0] == "now":          # (now@TRIAL_WORLDS=0,TRIAL_PUNCH=0: this tree with those numbers in app/trial.h)
        shutil.copytree(ROOT / "app", at / "app", ignore=shutil.ignore_patterns("build", "tests"))
        for k, v in (x.split("=") for x in what.split("@")[1].split(",")) if "@" in what else ():
            is_ = re.search(rf"^#define {k} \d+$", (at / "app/trial.h").read_text(), re.M)
            if not is_:
                raise SystemExit(f"app/trial.h has no {k}")
            if is_.group(0) != f"#define {k} {v}":
                swap(at / "app/trial.h", is_.group(0), f"#define {k} {v}")
    else:
        got = subprocess.run(["git", "-C", str(ROOT), "archive", what, "app"], capture_output=True)
        if got.returncode:
            raise SystemExit(got.stderr.decode())
        with tarfile.open(fileobj=io.BytesIO(got.stdout)) as t:
            t.extractall(at, filter="data")
    app = at / "app"
    swap(app / "load.h", "uint32_t pct = plat_cpu_pct(), late", "uint32_t pct = steady_load(), late")
    swap(app / "load.h", "static void load_look(uint32_t vibe)", LOAD.replace("#include <stdlib.h>\n", "#include <stdio.h>\n#include <stdlib.h>\n") + "static void load_look(uint32_t vibe)")
    swap(app / "app.c", "void app_render(int32_t *lr, uint32_t n, uint32_t master_q12)", "static void steady_render(int32_t *lr, uint32_t n, uint32_t master_q12)")
    (app / "app.c").write_text((app / "app.c").read_text() + TAIL)
    made = subprocess.run([sys.executable, ROOT / "base/tools/build.py", app, "--host"], capture_output=True, text=True)
    if made.returncode:
        raise SystemExit(made.stdout + made.stderr)
    return app / "build/host/zoomies_host"


def play(job):
    host, script, load, to = job
    shutil.rmtree(to, ignore_errors=True)
    to.mkdir(parents=True)
    env = {"PATH": "/usr/bin:/bin", "STEADY_OUT": str(to / "seconds")} | ({} if load == "clock" else {"STEADY_LOAD": load})
    r = subprocess.run([host, script, to], capture_output=True, env=env)
    midi = to / "midi_out.txt"
    return r.returncode, (to / "seconds").read_text().splitlines() if (to / "seconds").exists() else [], midi.read_text().splitlines() if midi.exists() else []


def let_go(before, after):
    """-> the note-offs that come sooner in `after` (the message, when before, when after), or None if the two differ in any other way"""
    import difflib
    gone, come = [], []
    for tag, i, j, k, l in difflib.SequenceMatcher(None, before, after, autojunk=False).get_opcodes():
        if tag != "equal":
            gone += before[i:j]
            come += after[k:l]
    split = lambda line: (line.split(" ms: ")[1], int(line.split(" ms: ")[0]))  # noqa: E731
    if len(gone) != len(come) or not all(re.fullmatch(r"\d+ ms: 8[0-9A-F] [0-9A-F]{2} [0-9A-F]{2} -> USB", line) for line in gone + come):
        return None
    moved = []
    for line in come:
        what, at = split(line)
        was = next((g for g in gone if split(g)[0] == what), None)
        if was is None or split(was)[1] <= at:
            return None
        gone.remove(was)
        moved.append((what, split(was)[1], at))
    return moved


def main():
    ap = argparse.ArgumentParser(description=__doc__, formatter_class=argparse.RawDescriptionHelpFormatter)
    ap.add_argument("a")
    ap.add_argument("b")
    ap.add_argument("--load", action="append", help="30, 95@5-10/30 or clock. Again for another")
    ap.add_argument("--only", help="one script, by its name")
    ap.add_argument("--let-go", action="store_true", help="the first build holds a note that was played while the band naps until PLAY: a note-off that comes sooner in the second is not a difference, and is printed")
    ap.add_argument("--out", type=Path, help="where to build and play them, if not app/build/steady: two of these at once need a place each")
    a = ap.parse_args()
    global OUT
    if a.out:
        OUT = a.out.resolve()
    scripts = [s for s in sorted((ROOT / "app/tests").glob("*.txt")) if not a.only or s.stem == a.only]
    (OUT).mkdir(parents=True, exist_ok=True)
    with ThreadPoolExecutor(2) as pool:
        hosts = list(pool.map(build, (a.a, a.b), "ab"))
    loads, wrong = a.load or LOADS, 0
    jobs = [(h, s, load, OUT / "out" / load.replace("/", "_") / k / s.stem) for load in loads for k, h in zip("ab", hosts) for s in scripts]
    # all of it at once, the longest first; but one at a time when the computer's clock is what they are told, or they would disturb each other
    order = sorted(jobs, key=lambda j: -sum(int(m) for m in re.findall(r"^wait (\d+)", j[1].read_text(), re.M)))
    with ThreadPoolExecutor(1 if "clock" in loads else max((os.cpu_count() or 4) * 3 // 4, 1)) as pool:
        done = dict(zip(map(str, order), pool.map(play, order)))
    got = [done[str(j)] for j in jobs]
    for n, load in enumerate(loads):
        bad, sooner, mine = 0, 0, got[2 * n * len(scripts):2 * (n + 1) * len(scripts)]
        one, two = mine[:len(scripts)], mine[len(scripts):]
        for s, x, y in zip(scripts, one, two):
            moved = let_go(x[2], y[2]) if a.let_go and x[1] == y[1] and x[1] and x[2] != y[2] else None
            for what, was, at in moved or []:
                print(f"  {s.stem}: {what} at {at} ms, when its note was over, and not at {was} ms, when PLAY was next pressed")
            sooner += len(moved or [])
            if not moved and (x[1] != y[1] or x[2] != y[2] or not x[1]):
                at = next((i for i, (p, q) in enumerate(zip(x[1], y[1])) if p != q), min(len(x[1]), len(y[1])))
                print(f"  {s.stem}: " + ("nothing was played" if not x[1] else f"the sound differs from second {at} on" if x[1] != y[1] else "the same sound") + ("" if x[2] == y[2] else ", and the MIDI differs"))
                bad += 1
            if x[0] or y[0]:
                print(f"  {s.stem}: its own checks failed ({x[0]}, {y[0]})")
                bad += load != "clock" and y[0] != 0 and x[0] != y[0]      # (both alike: the script is of a later instrument than either, such as one with another face behind FX. The same hands all the same, and what they play is held against each other above)
        few = " and ".join(str(sum(line.split()[1] != "6" for x in who for line in x[1])) for who in (one, two))
        print(f"load {load}: {a.a} and {a.b}, {len(scripts)} scripts, {sum(len(x[1]) for x in one) * 172 * 256 / 44100 / 60:.0f} minutes, {sum(len(x[2]) for x in one)} MIDI messages, "
              f"{few} seconds with fewer than six notes: " + ("NOT the same" if bad else "every sample and message the same" if not sooner else f"every sample the same, and every message but {sooner} note-off{'s' * (sooner != 1)} let go sooner"))
        wrong += bad
    return wrong != 0


if __name__ == "__main__":
    sys.exit(main())
