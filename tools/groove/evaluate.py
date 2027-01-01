#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Trying to show that it does not help: python3 tools/groove/evaluate.py [--md]

The rhythms of tools/groove/common.py on five seeds nobody looked at while it was written, in a rhythmic, a sparse and a bass-led place, the song off. Three things are played
with the same hand: the instrument as it is, the experiment (both ways), and the experiment given a shuffled rhythm with as many taps in the same stretch of time. Only the
notes are counted. That says what it does; whether anybody hears their own rhythm in it, or likes it, is what the listening page is for (tools/groove/audition.py)."""
import sys
from statistics import mean

from common import BAR, PLACES, RHYTHMS, TICKS, extra, probe, run, shuffled, step_of, taps

SEEDS = [52001, 52002, 52003, 52004, 52005]
BARS, AT = 20, 4                         # the hand begins on bar 4 (counting from 0), after four bars of the band alone
ARM = (AT - 1) * BAR


def onsets(notes, kinds, bar):
    """the steps of that bar on which one of those sounded, 0..15"""
    return {step_of(n[0]) - bar * 16 for n in notes if n[1] in kinds and bar * 16 <= step_of(n[0]) < bar * 16 + 16}


def alike(a, b):
    """how much two sets of steps are the same rhythm: 1 the same, 0 nothing in common"""
    return len(a & b) / len(a | b) if a | b else 1.0


def voice(vibe, way):
    """which of the probe's kinds the answering pet's notes are, in that place"""
    led = vibe == 8
    return ({0} if led else {2}) if way == 1 else ({2} if led else {0})


def today(tool, vibe, seed, rhythm):
    tp = taps(rhythm, AT)
    notes, ends, _, (_, most) = run(tool, vibe, seed, BARS, tp, song=0)
    plain, plain_ends, _, (_, most0) = run(tool, vibe, seed, BARS, song=0)
    mine, theirs = extra(notes, plain, since=tp[0][0])
    first, last = step_of(tp[0][0]), step_of(tp[-1][0])
    tapped = {step_of(t) - first for t, _ in tp}
    ans = sorted({step_of(n[0]) for n in mine if n[1] == 4 and n[3] == 102})
    hang = sorted(step_of(n[0]) for n in mine if n[1] == 4 and n[3] != 102 and not any(n[0] == t for t, _ in tp) and n[0] > tp[-1][0])
    bounce = [s for s in hang if s < first + 32]
    loop = {s - first - 32 for s in hang if first + 32 <= s < first + 64}
    return {"answer after": ans[0] - last if ans else None, "answer kept": len({s - ans[0] for s in ans} & tapped) / len(tapped) if ans else 0.0, "answer notes": len(ans),
            "anything after": (min(hang) - last) if hang else None, "bounces": len(bounce), "loop alike": alike(loop, tapped),
            "band changed": sum(n[1] < 4 for n in mine + theirs), "bars heard": round((max((n[0] for n in mine), default=tp[-1][0]) - tp[-1][0]) / BAR, 1),
            "learned": ends[-1][1], "most": most, "most plain": most0}


def candidate(tool, vibe, seed, rhythm, way, control=None):
    """control: the rhythm that was really tapped, when `rhythm` is what the answer is held against"""
    tp = taps(control or rhythm, AT)
    notes, ends, signs, (_, most) = run(tool, vibe, seed, BARS, tp, arm=[(ARM, way)], song=0)
    plain, plain_ends, _, (_, most0) = run(tool, vibe, seed, BARS, song=0)
    kinds = voice(vibe, way)
    first, last = step_of(tp[0][0]), step_of(tp[-1][0])
    took = next((t for t, s, _ in signs if s == 2), None)
    if took is None:
        return {"answered": False, "band changed": len(extra(notes, plain, range(4), tp[0][0])[0]), "most": most, "most plain": most0}
    bar0, length = step_of(took) // 16, next(l for t, s, l in signs if s == 2) // 16
    held = [s % (16 * length) for s, _ in rhythm] if max(s for s, _ in rhythm) < 16 * length else [s for s, _ in rhythm]
    want = [{s - 16 * k for s in held if 16 * k <= s < 16 * k + 16} for k in range(length)]
    got = [onsets(notes, kinds, bar0 + k) for k in range(8)]
    was = [onsets(plain, kinds, bar0 + k) for k in range(8)]
    gave = next((t for t, s, _ in signs if s == 1 and t > took), None)
    after = extra(notes, plain, range(4), (gave or took) + 2 * TICKS)
    mine, theirs = extra(notes, plain, range(4), took)
    others = [n for n in mine + theirs if n[1] not in kinds and n[1] != 4]
    return {"answered": True, "answer after": step_of(took) - last, "bars long": length,
            "kept": mean(len(g & want[k % length]) / len(want[k % length]) if want[k % length] else 1.0 for k, g in enumerate(got)),
            "added": mean(len(g - want[k % length]) for k, g in enumerate(got)),
            "alike": mean(alike(g, want[k % length]) for k, g in enumerate(got)), "alike own pattern": mean(alike(g, w) for g, w in zip(got, was)),
            "notes a bar": mean(map(len, got)), "own notes a bar": mean(map(len, was)),
            "band a bar": len([n for n in notes if n[1] < 4 and bar0 * BAR <= n[0] < (bar0 + 8) * BAR]) / 8, "band a bar plain": len([n for n in plain if n[1] < 4 and bar0 * BAR <= n[0] < (bar0 + 8) * BAR]) / 8,
            "same every bar": all(got[k] == got[k % length] for k in range(8)), "bars": (step_of(gave) - step_of(took)) // 16 if gave else None,
            "others changed": len(others), "same band afterwards": not after[0] and not after[1] and ends[-1][5] == plain_ends[-1][5], "most": most, "most plain": most0}


def interrupted(tool, vibe, seed, rhythm, way):
    """a tap a beat and a half into the answer: how many more notes of the answer there are before the next bar line"""
    tp = taps(rhythm, AT)
    _, _, signs, _ = run(tool, vibe, seed, BARS, tp, arm=[(ARM, way)], song=0)
    took = next(t for t, s, _ in signs if s == 2)
    stray = took + 6 * TICKS + 5
    notes, _, signs, _ = run(tool, vibe, seed, BARS, [*tp, (stray, 4)], arm=[(ARM, way)], song=0)
    plain, _, _, _ = run(tool, vibe, seed, BARS, song=0)
    line = (stray // BAR + 1) * BAR
    kinds = voice(vibe, way)
    more = [n for n in extra(notes, plain, kinds, stray + TICKS)[0] if n[0] < line - 6]
    again = next((t for t, s, _ in signs if s == 2 and t > stray), None)
    return len(more), (step_of(again) - step_of(stray)) if again else None


def span(xs, digits=0):
    xs = [x for x in xs if x is not None]
    if not xs:
        return "-"
    lo, hi = min(xs), max(xs)
    f = (lambda x: f"{x:.{digits}f}") if digits else (lambda x: str(int(x)))
    return f(lo) if lo == hi else f"{f(lo)}..{f(hi)}"


def main():
    t0, t1 = probe(0), probe(2)          # (2: the audition's build, which has both ways)
    md = "--md" in sys.argv
    runs = [(v, s) for v, _, _ in PLACES for s in SEEDS]
    out = []

    def table(title, head, rows):
        out.append(f"\n**{title}**\n" if md else f"\n{title}")
        if md:
            out.append("| " + " | ".join(head) + " |\n|" + " --- |" * len(head))
            out.extend("| " + " | ".join(map(str, r)) + " |" for r in rows)
        else:
            out.extend("    " + "; ".join(f"{h}: {c}" for h, c in zip(head, r)) for r in rows)

    rows = []
    for name, r in RHYTHMS.items():
        got = [today(t0, v, s, r) for v, s in runs]
        rows.append((name, len(r), f"{sum(g['answer notes'] > 0 for g in got)}/{len(got)}", span(g["answer after"] for g in got), f"{mean(g['answer kept'] for g in got):.2f}", span(g["bounces"] for g in got),
                     f"{mean(g['loop alike'] for g in got):.2f}", span([g["bars heard"] for g in got], 1), sum(g["learned"] for g in got), sum(g["band changed"] > 0 for g in got)))
    table(f"The instrument as it is ({len(runs)} runs a row: {len(SEEDS)} seeds, {len(PLACES)} places)",
          ("tapped", "taps", "Pancake answered", "his first note, steps after the last tap", "share of the tapped steps in his answer", "bounces in the two bars after", "the yarn two bars on, alike to the taps (1 the same)",
           "bars until nothing of it is heard", "became the tune", "runs in which a pet's own note changed"), rows)

    for way, who in ((1, "the low pattern answers"), (2, "the tune answers")):
        rows = []
        for name, r in RHYTHMS.items():
            got = [candidate(t1, v, s, r, way) for v, s in runs]
            yes = [g for g in got if g["answered"]]
            if not yes:
                rows.append((name, len(r), f"0/{len(got)}", *["-"] * 9, sum(g["band changed"] > 0 for g in got)))
                continue
            rows.append((name, len(r), f"{len(yes)}/{len(got)}", span(g["answer after"] for g in yes), span(g["bars long"] for g in yes), f"{mean(g['kept'] for g in yes):.2f}", f"{mean(g['added'] for g in yes):.2f}",
                         f"{mean(g['alike own pattern'] for g in yes):.2f}", f"{mean(g['notes a bar'] for g in yes):.1f} ({mean(g['own notes a bar'] for g in yes):.1f})",
                         f"{mean(g['band a bar'] for g in yes):.1f} ({mean(g['band a bar plain'] for g in yes):.1f})", f"{sum(g['same every bar'] for g in yes)}/{len(yes)}",
                         f"{sum(g['same band afterwards'] for g in yes)}/{len(yes)}", sum(g["others changed"] > 0 for g in yes)))
        table(f"The experiment, way {way}: {who}",
              ("tapped", "taps", "answered", "first note, steps after the last tap", "bars long", "share of the tapped steps it plays", "notes a bar on steps nobody tapped", "alike to what that pet would have played",
               "its notes a bar (its own pattern's)", "the whole band's notes a bar (untouched)", "the same every bar", "the untouched band again afterwards", "runs in which another pet changed"), rows)

    # the control: is the answer this rhythm's, or would any rhythm of six taps have done?
    rows = []
    six = [n for n, r in RHYTHMS.items() if len(r) == 6 and max(s for s, _ in r) < 16]
    for way in (1, 2):
        for name in six:
            r, sh = RHYTHMS[name], shuffled(RHYTHMS[name])
            true = [candidate(t1, v, s, r, way)["alike"] for v, s in runs]
            ctrl = [candidate(t1, v, s, r, way, control=sh)["alike"] for v, s in runs]
            old = [today(t0, v, s, r)["loop alike"] for v, s in runs], [alike({a - sh[0][0] for a, _ in r}, {a - sh[0][0] for a, _ in sh})]
            rows.append((way, name, [s for s, _ in r], [s for s, _ in sh], f"{mean(true):.2f}", f"{mean(ctrl):.2f}", f"{sum(a > b for a, b in zip(true, ctrl))}/{len(true)}", f"{mean(old[0]):.2f}"))
    table("The control: the same hand, a shuffled rhythm. How alike the answer is to the rhythm it is held against (1 the same steps, 0 none in common)",
          ("way", "rhythm", "its steps", "the shuffled one's", "answer to it", "answer to the shuffled one", "runs in which the true one is more alike", "today's yarn, two bars on"), rows)

    # a tap over the answer; and what it costs in the queues
    rows = []
    for way in (1, 2):
        got = [interrupted(t1, v, s, RHYTHMS["one key, six taps"], way) for v, s in runs]
        rows.append((way, span(g[0] for g in got), span(g[1] for g in got)))
    table("A tap a beat and a half into the answer", ("way", "notes of the answer after it, before the next bar line", "steps until it answers again (with that tap added)"), rows)
    most = [(candidate(t1, v, s, r, w), today(t0, v, s, r)) for v, s in runs for r in (RHYTHMS["a burst, all over the keys"], RHYTHMS["one key, six taps"]) for w in (1, 2)]
    table("Room in the queues (music.h: 16 events a tick, 24 notes waiting)",
          ("", "the most in one tick", "the most waiting at once"),
          [("untouched", max(a["most plain"][0] for a, _ in most), max(a["most plain"][1] for a, _ in most)), ("today, tapped", max(b["most"][0] for _, b in most), max(b["most"][1] for _, b in most)),
           ("the experiment, tapped", max(a["most"][0] for a, _ in most), max(a["most"][1] for a, _ in most))])
    print("\n".join(out))
    return 0


if __name__ == "__main__":
    sys.exit(main())
