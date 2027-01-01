#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""What the candidate sounds of app/trial/worlds.h change, read from the two files themselves: each place's row in app/vibes.h against its candidate row, number by number.

    python3 tools/trial/worlds.py

The numbers are not typed by hand here, so the list can't fall behind the code. A number that isn't listed is the same in both."""
import re
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
ORDER = ["VIBE_BIG_ROOM", "VIBE_3AM", "VIBE_SOFA", "VIBE_RUST_CLAWS"]    # the rows of CANDIDATE[], as app/trial/worlds.h candidate() hands them out


def braces(text, at):
    """the text from the { at `at` to the } that closes it"""
    depth, i = 0, at
    while True:
        depth += {"{": 1, "}": -1}.get(text[i], 0)
        if not depth:
            return text[at:i + 1]
        i += 1


def clean(text):
    return re.sub(r"/\*.*?\*/", "", text, flags=re.S)


def flat(body):
    """a C initialiser -> [(where, value)], in order"""
    out, stack, count, name = [], [], [0], None
    for tok in re.findall(r"\.\w+\s*=|[{},]|[^{},\s][^{},]*", body):
        tok = tok.strip()
        if tok.endswith("="):
            name = tok[1:-1].strip()
        elif tok == "{":
            stack.append(name if name else f"[{count[-1]}]")
            count.append(0)
            name = None
        elif tok == "}":
            stack.pop()
            count.pop()
            if count:
                count[-1] += 1
        elif tok == ",":
            name = None
        else:
            for part in re.split(r"\s+(?=[A-Z_]+\()", tok):             # (FEEL(...) follows its neighbour without a comma)
                where = ".".join(s for s in stack[1:] if s) + (f".{name}" if name else f"[{count[-1]}]")
                out.append((where.lstrip(".").replace(".[", "["), part))
                count[-1] += 1
            name = None
    return out


# the numbers that have no name in a row, by their place: app/sound/sound.h snd_vibe_t and made_t
NAMES = {"snd": ["cutoff", "trim", "bass_saw"], "snd.lead": ["hold", "cut", "bell"], "snd.spark": ["bell", "metal", "shape", "open", "length"],
         "snd.chord": ["cut", "reso", "cross", "under", "over", "in", "out", "breath", "touch"], "snd.bass": ["open", "pluck", "stay", "fall", "slide"],
         "snd.pancake": ["kind", "stiff", "dull", "breath", "loud"], "snd.zed": ["kind", "stiff", "dull", "breath", "loud"]}


def named(pairs):
    for where, v in pairs:
        m = re.fullmatch(r"(.*)\[(\d+)\]", where)
        if m and m.group(1) in NAMES and int(m.group(2)) < len(NAMES[m.group(1)]):
            where = f"{m.group(1)}.{NAMES[m.group(1)][int(m.group(2))]}"
        yield where, v


def main():
    vibes, trial = clean((ROOT / "app/vibes.h").read_text()), re.sub(r"^#.*$", "", clean((ROOT / "app/trial/worlds.h").read_text()), flags=re.M)
    table = braces(trial, trial.index("{", trial.index("CANDIDATE[] =")))
    rows, i = [], 1
    while "{" in table[i:]:
        i = table.index("{", i)
        rows.append(braces(table, i))
        i += len(rows[-1])
    if len(rows) != len(ORDER):
        sys.exit(f"{len(rows)} candidate rows, and {len(ORDER)} places to give them to")
    for name, row in zip(ORDER, rows):
        at = vibes.index(f"[{name}] = ")
        a, b = dict(named(flat(braces(vibes, vibes.index("{", at))))), dict(named(flat(row)))
        print(name.replace("VIBE_", "").replace("_", " ") + (" (TRIAL_WORLDS bit 8: chosen after listening, in no release yet)" if name == "VIBE_RUST_CLAWS" else ""))
        for w in [w for w in b if w in a] + [w for w in b if w not in a] + [w for w in a if w not in b]:
            if a.get(w) != b.get(w):
                print(f"  {w:22} {a.get(w, '(0: not set)'):>14}  ->  {b.get(w, '(0: not set)')}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
