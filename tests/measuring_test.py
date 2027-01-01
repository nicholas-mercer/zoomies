#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The measuring build (tools/measuring_build.py) in the simulator: it builds, plays the same creation as the ordinary one, and answers with
every number docs/implementation/FM1-MEASURING.md asks for. The ordinary build has none of them. The times themselves are this computer's."""
import os
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
import share_test as fm1  # noqa: E402

for more in ([], ["--sliced"]):
    made = subprocess.run([sys.executable, ROOT / "tools/measuring_build.py", "--host", *more], capture_output=True, text=True)
    if made.returncode:
        raise SystemExit(made.stdout + made.stderr)
fm1.buttons()
fm1.OUT = ROOT / "app/build/measuring/test"
plain = fm1.Zoomies("plain")
fm1.HOST = ROOT / "app/build/measuring/app/build/host/zoomies_host"
timed = fm1.Zoomies("timed")
names, kept = [], []
for z in (plain, timed):
    z.wait(4000)
    z.white(3)
    z.wait(4000)
    kept.append(z.c.read(0))             # (before the numbers: the more of them, the longer it plays on)
    names.append([p["name"] for p in z.c.params()])
fm1.check("it plays the same, step for step", kept[0] == kept[1])
fm1.check("the ordinary build has only the ordinary numbers", len(names[0]) == 8 + 18, len(names[0]))
fm1.check("the measuring one has 36 more, and the companion has room for 64", names[1][:26] == names[0] and len(names[1]) == 26 + 36, len(names[1]))
fm1.check("and each has a name", all(names[1]) and "Second core's voices" in names[1] and "Interrupt stack left" in names[1], names[1])
was, now = plain.c.hello()["extras"], timed.c.hello()["extras"]
fm1.check("only the measuring one says it is one, and whose", was == {"sound": "1", "groove": "1"} and now.get("sound") == "1" and now.get("groove") == "1" and now.get("build") == "measuring" and now.get("cores") == "2" and now.get("commit"), (was, now))


def numbers(z):
    ps = z.c.params()
    v = z.c.get([p["id"] for p in ps])
    return {(p["group"], p["name"]): v[p["id"]] for p in ps}


one = numbers(timed)
timed.c.write(3, kept[1])                # (a box: written at once)
two = numbers(timed)
fm1.check("a save is counted, and timed", two["Saving", "Saves"] == one["Saving", "Saves"] + 1, (one["Saving", "Saves"], two["Saving", "Saves"]))
fm1.check("the simulator has no late blocks, and doesn't make any up", not any(v for (g, _), v in two.items() if g == "Too late, by when"))
plain.link.close()
timed.link.close()
# the trial's (docs/performance/TRIAL.md): the measuring build but for the rub-out, what it calls itself, and one number. The simulator has no flash to rub out, so
# what the bites do is late_test.c's and save_test.c's
fm1.HOST = ROOT / "app/build/measuring/app-sliced/build/host/zoomies_host"
trial = fm1.Zoomies("sliced")
trial.wait(4000)
trial.white(3)
trial.wait(4000)
fm1.check("the trial's plays the same", trial.c.read(0) == kept[1])
fm1.check("it has the same numbers and one more", [p["name"] for p in trial.c.params()] == names[1] + ["Rub-outs that did not pause"])
fm1.check("which is nothing here", numbers(trial)["Saving", "Rub-outs that did not pause"] == 0)
said = trial.c.hello()["extras"]
fm1.check("and says which it is", said == {**now, "erase": "sliced"}, said)
trial.link.close()
a, b = (ROOT / "app/build/measuring" / d for d in ("app", "app-sliced"))
files = sorted(f.relative_to(a) for f in a.rglob("*") if f.is_file() and "build" not in f.relative_to(a).parts)
other = [str(f) for f in files if (a / f).read_bytes() != (b / f).read_bytes()]
fm1.check("nothing else in it differs", other == ["app.h", "load.h"], other)
fm1.check("no other build asks for it", not any(b"define FM1B_ERASE_SLICED" in f.read_bytes() for d in (a, ROOT / "app") for f in d.glob("*.h")))
# what it says of late blocks, against a model of the FM-1's audio interrupt and its flash
app, late = ROOT / "app/build/measuring/app", ROOT / "app/build/measuring/late_test"
subprocess.run([os.environ.get("CC", "cc"), "-O2", "-std=gnu99", "-Wall", "-Wextra", "-Wno-unused-function", "-DPLAT_HOST", f"-I{ROOT}/base/include", f"-I{ROOT}/base/device", f"-I{app}",
                "-o", late, ROOT / "tests/late_test.c"], check=True)
r = subprocess.run([late], capture_output=True, text=True)
fm1.check("late blocks are put down to the right time", r.returncode == 0, r.stdout)
print(f"measuring: {fm1.fails} FAILED" if fm1.fails else "measuring: the ordinary build is left alone")
sys.exit(fm1.fails != 0)
