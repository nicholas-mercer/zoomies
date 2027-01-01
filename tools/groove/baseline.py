#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What the instrument as it is does with something tapped: python3 tools/groove/baseline.py [--md]

Seven rhythms (tools/groove/common.py), three places, three seeds, the song off so that everybody plays. Each is held against the same seed with nothing tapped, note for
note. It says what was observed, not what the comments in music.c intend. --md: the table as docs/borrow-my-groove/README.md has it."""
import sys

from common import BAR, KIND, PLACES, RHYTHMS, TICKS, extra, gaps, probe, run, step_of, taps

SEEDS = [41001, 41002, 41003]
BARS = 20


def one(tool, vibe, seed, tapped, **more):
    notes, ends, _, _ = run(tool, vibe, seed, BARS, tapped, song=0, **more)
    plain, plain_ends, _, _ = run(tool, vibe, seed, BARS, song=0, **more)
    first, last = tapped[0][0], tapped[-1][0]
    mine, theirs = extra(notes, plain, since=first)
    yours = [n for n in mine if n[1] == 4 and any(n[0] == t for t, _ in tapped)]
    answer = [n for n in mine if n[1] == 4 and n[3] == 102]
    rest = [n for n in mine if n[1] == 4 and n not in yours and n not in answer]
    band = [n for n in mine + theirs if n[1] < 4]
    out = {
        "taps": len(tapped), "sounded at once": len(yours),
        "answer notes": len(answer),
        "answer after (steps)": step_of(answer[0][0]) - step_of(last) if answer else None,
        "answer has the rhythm": bool(answer) and gaps(sorted({step_of(n[0]) for n in answer})) == gaps(sorted({step_of(t) for t, _ in tapped}))[:len({step_of(n[0]) for n in answer}) - 1],
        "answer's notes are the keys tapped": bool(answer) and {n[2] for n in answer} <= {n[2] for n in yours},
        "yarn came round again": len(rest), "last yarn (bars after)": round((max(n[0] for n in mine if n[1] == 4) - last) / BAR, 1) if mine else 0,
        "learned": ends[-1][1] == 1,
        "band's notes changed": len(band), "who": sorted({KIND[n[1]] for n in band}),
        "patterns changed": ends[-1][5] != plain_ends[-1][5],
    }
    return out


def main():
    tool = probe(0)
    rows = []
    for name, rhythm in RHYTHMS.items():
        for again in (None, 32):
            if again and name in ("one key, then thinking", "a burst, all over the keys", "very sparse, two taps"):
                continue
            got = [one(tool, vibe, seed, taps(rhythm, again=again)) for vibe, _, _ in PLACES for seed in SEEDS]
            n = len(got)
            says = lambda k: sum(bool(g[k]) for g in got)  # noqa: E731
            lat = sorted({g["answer after (steps)"] for g in got if g["answer after (steps)"] is not None})
            rows.append((name + (", twice" if again else ""), got[0]["taps"], f"{says('answer notes')}/{n}", "-" if not lat else f"{lat[0]}..{lat[-1]}" if len(lat) > 1 else str(lat[0]),
                         f"{says('answer has the rhythm')}/{n}", f"{says('learned')}/{n}", f"{says('band\'s notes changed')}/{n}", f"{says('patterns changed')}/{n}",
                         f"{min(g['last yarn (bars after)'] for g in got)}..{max(g['last yarn (bars after)'] for g in got)}",
                         ", ".join(sorted({w for g in got for w in g["who"]})) or "nobody"))
    head = ("tapped", "taps", "Pancake answered", "answer began, steps after the last tap", "answer kept the rhythm", "became the tune", "a pet's own notes changed", "a pattern changed", "yarn last heard, bars after", "whose notes changed")
    if "--md" in sys.argv:
        print("| " + " | ".join(head) + " |\n|" + " --- |" * len(head))
        for r in rows:
            print("| " + " | ".join(map(str, r)) + " |")
    else:
        for r in rows:
            print("\n" + r[0])
            for h, v in zip(head[1:], r[1:]):
                print(f"    {h}: {v}")
    # the two things a table cannot say: what is lost of a burst, and that a key's loudness never arrives
    vibe, seed = PLACES[0][0], SEEDS[0]
    burst = taps(RHYTHMS["a burst, all over the keys"])
    notes, _, _, _ = run(tool, vibe, seed, BARS, burst, song=0)
    plain, _, _, _ = run(tool, vibe, seed, BARS, song=0)
    mine, _ = extra(notes, plain, since=burst[0][0])
    ans = sorted({step_of(n[0]) for n in mine if n[1] == 4 and n[3] == 102})
    print(f"\nthe burst: {len(burst)} taps on steps {[step_of(t) - step_of(burst[0][0]) for t, _ in burst]}; his answer has {len(ans)} notes, on steps {[s - ans[0] for s in ans] if ans else []} of it"
          f" (he keeps the last {8} he heard)")
    return 0


if __name__ == "__main__":
    sys.exit(main())
