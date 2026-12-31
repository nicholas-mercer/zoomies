#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""PAWS ON IN TIME over 1 1 and 2 2, the ordinary one: tests/timed_test.c's own questions (in time at every length of bar, safe, let go of, back at rest, every world), asked of them.
Its comparison with the released sound is left out: tests/timed_test.py asks that of 0 0.
    python3 tools/feel/timed.py          about a quarter of a minute"""
import concurrent.futures as cf
import sys
from pathlib import Path

sys.path.insert(0, str(Path(__file__).resolve().parents[2] / "tests"))
import timed_test as T  # noqa: E402

T.OUT.mkdir(parents=True, exist_ok=True)
ASK = [("bar", i) for i in range(8)] + [("let_go",), ("rest",), ("beat",)] + [("place", v) for v in range(9)]
bad = 0
with cf.ThreadPoolExecutor(6) as ex:
    list(ex.map(lambda p: T.compile_(T.ROOT / "app", T.OUT / f"feel{p}{p}", f"-DFEEL_MOVE={p}", f"-DFEEL_TOUCH={p}"), (1, 2)))
    for p in (1, 2):
        for ask, (code, said) in zip(ASK, ex.map(lambda a: T.run(f"feel{p}{p}", *a), ASK)):
            if code:
                bad += 1
                print(f"FAIL move {p}, touch {p}, {ask}\n{said}")
        print(f"move {p}, touch {p}: {len(ASK)} questions asked")
print("in time, and back, in both" if not bad else f"{bad} wrong")
sys.exit(bad != 0)
