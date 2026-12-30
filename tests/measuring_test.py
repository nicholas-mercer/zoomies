#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The measuring build (tools/measuring_build.py) in the simulator: it builds, plays the same creation as the ordinary one, and answers with
every number docs/implementation/FM1-MEASURING.md asks for. The ordinary build has none of them. The times themselves are this computer's."""
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
import share_test as fm1  # noqa: E402

made = subprocess.run([sys.executable, ROOT / "tools/measuring_build.py", "--host"], capture_output=True, text=True)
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
fm1.check("the ordinary build has only the ordinary numbers", len(names[0]) == 6 + 18, len(names[0]))
fm1.check("the measuring one has 25 more", names[1][:24] == names[0] and len(names[1]) == 24 + 25, len(names[1]))
fm1.check("and each has a name", all(names[1]) and "Second core's voices" in names[1] and "Interrupt stack left" in names[1], names[1])
plain.link.close()
timed.link.close()
print(f"measuring: {fm1.fails} FAILED" if fm1.fails else "measuring: the ordinary build is left alone")
sys.exit(fm1.fails != 0)
