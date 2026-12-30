#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How the creations here were made: in the simulator built from v1.1.0-beta1's app/ (nothing under app/ differs at 72fdbaf), its own
keys and knobs, read back over its own USB protocol. Kept for the record. Don't run it again: later builds must open THESE files.
    git switch --detach v1.1.0-beta1 && ./build.sh --host && python3 tests/fixtures/v1/make.py OUTDIR"""
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[3]
sys.path.insert(0, str(ROOT / "tests"))
import share_test as fm1  # noqa: E402

out = Path(sys.argv[1])
fm1.OUT = out / "sim"
fm1.buttons()
for vibe in range(8):
    z = fm1.Zoomies(f"v{vibe}")
    for _ in range(vibe):
        z.link.cmd("turn 2 1")
        z.wait(400)
    for _ in range(vibe % 3 + 1):
        z.button("ARP")
        z.wait(300)
    z.link.cmd(f"turn 1 {vibe * 3 - 8}")
    z.link.cmd(f"turn {3 + vibe % 4} {5 - vibe}")
    z.wait(7000 + 1700 * vibe)
    for k in (2 + vibe, 9, 15 - vibe):
        z.white(k)
        z.wait(400)
    z.wait(3000)
    if vibe % 2:                         # half of them caught, the other half still wandering
        z.button("SEQ")
        z.wait(2500)
    (out / f"vibe{vibe}-{'caught' if vibe % 2 else 'wandering'}.zoomies").write_bytes(z.c.read(0))
    z.link.close()
