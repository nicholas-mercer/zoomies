#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""Asking a cat, in the simulator: every control has its own card wherever you ask from, nothing you ask about happens, and
nothing goes off when you leave. The strongest of them plays the same minute twice, once with everything on the FM-1 asked
about meanwhile, and wants the same notes out over MIDI and the same state."""
import os, re, subprocess, sys, tempfile
from concurrent.futures import ThreadPoolExecutor

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import share_test  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
HOST = os.path.join(ROOT, "app/build/host/zoomies_host")
BTN = "FX SEL ENV LFO EDIT GLO HOME SAVE ARP SEQ PLAY REC OCT- OCT+".split()
HELLO, KNOB, SELECT, ALGO, PRESETS, YARN, TAP, EMPTY, FULL, B0 = 0, 1, 37, 38, 39, 40, 41, 42, 43, 44
BLACK = B0 + len(BTN)
btn = lambda n: B0 + BTN.index(n)
HELP, BAND, BOXES, PETS = 10, 8, 9, 11
STATE = ("sound zoom vibe bpm key root mood own octave seed bed song caught charge toy boxes yarn bond moodsoff asleep playing").split()
PAGES = {0: [], 1: ["EDIT"], 2: ["EDIT", "EDIT"], 3: ["ENV"], 4: ["LFO"], 5: ["FX"], 6: ["SEL"], 7: ["HOME"], BAND: ["GLO"], BOXES: ["SAVE"],
         PETS: ["SEL", "SEL"]}
fails, checks = [], 0


def run(lines):
    with tempfile.TemporaryDirectory() as d:
        f = os.path.join(d, "s.txt")
        open(f, "w").write("\n".join(lines) + "\n")
        r = subprocess.run([HOST, f, d], capture_output=True, text=True)
        return r.stdout + r.stderr


def script(name, *lines):
    """a script whose expects must hold"""
    flat = [x for l in lines for x in ([l] if isinstance(l, str) else l)]
    out = run(flat)
    bad = [x for x in out.splitlines() if x.startswith("FAIL") or "unknown" in x]
    n = sum(x.split()[0] in ("expect", "said", "unsaid", "said_none", "expect_out", "expect_no_out") for x in flat if x)
    if "simulated" not in out:
        bad.append("did not finish: " + out[-200:])
    return name, n, bad


def state():
    return ["expect %s -99999" % s for s in STATE]


def read(out):
    return {m[1]: int(m[2]) for m in re.finditer(r"FAIL expect (\S+) == -99999, got (-?\d+)", out)}


def notes(out):
    return re.findall(r"  out (\w\w \w\w \w\w) ->", out)


def go(page):
    return [x for b in PAGES[page] for x in ("tap " + b, "wait 60")] + ["expect page %d" % page]


def every():
    """each control: how to touch it, and its card (the white keys and knobs 1 to 4 depend on where you are)"""
    t = [("turn SELECT 1", SELECT), ("turn ALGO 9", ALGO), ("turn PRESET 2", PRESETS)]
    t += [("tap " + b, btn(b)) for b in BTN if b != "GLO"]
    return t + [("tapkey b%d" % i, BLACK + i) for i in range(11)]


W = "wait 60"
jobs = []
add = lambda *a: jobs.append(a)

# every page: its own four knobs, the right white keys, and back to where you were. GLO held each time, and let go at once
for page in PAGES:
    knobs = 6 if page == PETS else 0 if page == BOXES else page
    white = {BOXES: EMPTY, BAND: TAP}.get(page, YARN)
    s = ["wait 1200", go(page)]
    for touch, card in [("turn K%d 3" % (k + 1), KNOB + knobs * 4 + k) for k in range(4)] + [("tapkey w3", white)]:
        s += ["press GLO", W, touch, W, "expect page %d" % HELP, "expect asked %d" % card, "expect from %d" % page, "release GLO", "wait 200",
              "expect page %d" % HELP, "expect asked %d" % card, "tap GLO", W, "expect page %d" % page]
    add("page %d: its knobs and keys" % page, *s)

# all the rest: held, and then with the page left open; twice each, and quickly
s = ["wait 1200", "press GLO", "wait 60"]
for touch, card in every():
    s += [touch, W, "expect asked %d" % card]
s += ["release GLO", W]
for touch, card in every():
    s += [touch, W, touch, "wait 700", touch, W, "expect asked %d" % card, "expect page %d" % HELP]
s += ["press GLO", "wait 750", "expect asked %d" % btn("GLO"), "release GLO", W, "expect page %d" % HELP, "tap GLO", W, "expect page 0"]
add("every button, knob and black key", *s)

# by THE BAND, for anyone
add("by THE BAND", "wait 1200", "tap GLO", W, "expect page 8", "tap GLO", W, "expect page 10", "expect asked 0", "expect from 8", "tap GLO", W,
    "expect page 8", "tap HOME", W, "expect page 0")

# what was pressed as a question stays one until it is let go
for b in "HOME ARP SEL PLAY SEQ REC SAVE EDIT OCT+".split():
    add("%s held right through" % b, "wait 1200", "expect playing 1", "press GLO", W, "press " + b, "wait 300", "release GLO", W, "tap GLO", W, "expect page 0",
        "wait 2500", "release " + b, "wait 300", "expect page 0", "expect seed 7", "expect playing 1", "expect caught 0", "expect moodsoff 0",
        "expect asleep 0", "expect octave 0", "expect charge 0", "expect p0 50")
add("a toy key held right through", "wait 1200", "press GLO", W, "key b8 down", W, "expect toy 0", "release GLO", W, "tap GLO", W, "expect page 0", "expect toy 0",
    "wait 500", "expect toy 0", "key b8 up", W, "expect toy 0", "key b8 down", W, "expect toy >0", "key b8 up", W, "expect toy 0")
full = ["wait 1200", "tap SAVE", W, "tapkey w0", "wait 300", "expect boxes 1", "turn K1 5", W, "expect p0 60"]
add("a full box held right through", *full, "press GLO", W, "key w0 down", W, "expect asked %d" % FULL, "release GLO", W, "tap GLO", W, "expect page 9",
    "wait 1500", "key w0 up", W, "expect p0 60", "expect boxes 1", "tapkey w0", W, "expect p0 50")
add("an empty box held right through", *full, "press GLO", W, "key w5 down", W, "expect asked %d" % EMPTY, "release GLO", W, "tap GLO", W, "wait 1500",
    "key w5 up", W, "expect boxes 1", "tapkey w5", W, "expect boxes >1")

# what was held before is not cut off, not stuck, not started again; a hold still being counted is off
add("a toy held before", "wait 1200", "key b8 down", W, "expect toy >0", "press GLO", "wait 800", "expect page 10", "expect toy >0", "expect asked 0",
    "release GLO", W, "expect toy >0", "key b8 up", W, "expect toy 0", "tap GLO", W, "expect toy 0")
add("a toy held before, and let go after", "wait 1200", "key b8 down", W, "press GLO", "wait 800", "release GLO", W, "tap GLO", W, "expect toy >0",
    "key b8 up", W, "expect toy 0")
add("HOME held before", "wait 1200", "tap ARP", W, "expect seed >7", "press HOME", "wait 200", "press GLO", W, "tap FX", W, "expect page 10",
    "wait 3000", "release GLO", "release HOME", W, "expect page 10", "expect seed >7", "tap GLO", W, "expect page 0")
add("a box held before", *full, "key w0 down", "wait 200", "press GLO", W, "tap FX", "wait 1500", "expect page 10", "release GLO", "key w0 up", W, "tap GLO", W,
    "expect p0 60", "expect boxes 1")

# turns: never changed, never played back; and one that comes with GLO is a question from its first click
add("turns are not saved up", "wait 1200", "turn K1 5 20", "press GLO", "spin K1 9", "wait 20", "expect p0 60", "expect asked 1", "spin K1 9", "spin ALGO 9",
    "spin PRESET 3", "spin SELECT 2", W, "release GLO", W, "spin K1 9", "tap GLO", "wait 300", "expect page 0", "expect p0 60", "expect zoom 44", "expect vibe 0",
    "turn K1 1", W, "expect p0 62")
add("several at once", "wait 1200", "press GLO", W, "press ARP", "press SEQ", "key b10 down", "key w3 down", "turn K2 3", W, "expect page 10", "release GLO", "release ARP",
    "key w3 up", "release SEQ", "key b10 up", W, "tap GLO", "wait 300", "expect seed 7", "expect caught 0", "expect yarn 0", "expect charge 0", "expect p1 50")

# how it is right now
add("a clock from outside", "wait 600", "midi USB FA 00 00", "clock 100 25", "expect led 1", "tap GLO", W, "press GLO", W, "turn K1 9", "clock 8 25",
    "expect asked %d" % (KNOB + 32), "expect note 1", "release GLO", "clock 8 25", "expect page 10", "expect playbpm >98", "expect playbpm <102",
    "midi USB FC 00 00", "wait 100", "expect playing 0", "expect page 10", "midi USB FB 00 00", "clock 60 25", "expect playing 1", "wait 1500",
    "expect led 0", "expect page 10", "tap GLO", W, "expect page 8", "expect bpm >98", "expect bpm <102")
add("notes tell the truth", "wait 1200", "listen", "press GLO", W, "tap SEQ", W, "said free to wander", "release GLO", W, "tap GLO", W, "tap SEQ", W,
    "press GLO", W, "tap SEQ", W, "said caught. SEQ lets go", "tapkey b1", W, "said Now: up, and playing", "tap SEL", W, "said moods in the music",
    "release GLO", W, "tap GLO", W, "tapkey b1", W, "press GLO", W, "tapkey b1", W, "said in bed, so silent", "release GLO", "expect bed 1")
add("a save that fails", "wait 1200", "flash_fail 1", "turn K1 5", "wait 11000", "expect unsaved 1", "press GLO", "wait 800", "release GLO", W, "expect page 10",
    "expect unsaved 1", "flash_fail 0", "tap GLO", W, "turn K1 1", "wait 12000", "expect unsaved 0")

# a screen reader hears it once: what, why, how it is, and the way out
add("spoken", "wait 1200", "listen", W, "said Hold GLO", "press GLO", W, "turn K1 5 60", "said KNOB 1: BRIGHT. The filter.", W, "turn K1 5 60", "said_none", "wait 400",
    "release GLO", "wait 5000", "said_none", "tapkey b7", W, "said Counted from the left. Tap GLO to go back.", "tap GLO", W, "unsaid GLO")

# THE BAND: a white key held gives tempo, key, mood and swing back, HOME takes that back, and GLO held no longer does it
own = ["wait 1200", "tap GLO", W, "turn K1 -6", "turn K2 4", W, "expect bpm 118", "expect key 9", "expect own 1"]
add("back to the vibe's own", *own, "key w3 down", "wait 1000", "expect bpm 118", "wait 300", "expect bpm 124", "expect root 53", "expect own 0", "key w3 up", W,
    "expect bpm 124", "press HOME", "wait 700", "release HOME", W, "expect bpm 118", "expect key 9")
add("GLO held restores nothing", *own, "press GLO", "wait 2000", "release GLO", W, "expect page 10", "tap GLO", W, "expect bpm 118", "expect key 9")
add("a white key asked about restores nothing", *own, "press GLO", W, "key w3 down", W, "release GLO", W, "tap GLO", "wait 2000", "key w3 up", W, "expect bpm 118")

# whose words: the band's, the band's where G has the tune, and the loop's as they always were. Asked for here, never played
def cards(*pairs):
    return [x for touch, words in pairs for x in (touch, W, "said " + words)]


MIS, CREW, SOFA = ["tap HOME", W], ["tap SEL", W], [x for _ in range(5) for x in ("turn PRESET 1", "wait 200")] + ["expect vibe 8", "expect look 3"]
ask, stay = ["press GLO", W], ["release GLO", W, "tap GLO", W]
back = stay + ["tap HOME", W]
crew = lambda *w: CREW + ask + cards(("turn K1 3", w[0]), ("turn K3 3", w[1])) + back
mischief = lambda *w: MIS + ask + cards(("turn K1 3", w[0]), ("turn K4 3", w[1])) + back
add("the band's own words", "wait 1200", "listen", "expect engine 1", ask, cards(("tapkey w3", "from the next 8 bars, we all know it"), ("tap SEQ", "Keeps these 8 bars, all of us"),
    ("tapkey b0", "No me, no bass"), ("tapkey b1", "I'm the tune!")), stay, mischief("How far we stray", "How much of each 2 bars"), crew("the tune, and your yarn", "the bass."),
    "expect yarn 0", "expect caught 0", "expect yours 0", "expect seed 7", "expect p0 50")
add("where G has the tune", "wait 1200", "listen", SOFA, ask, cards(("tapkey w3", "from the next 8 bars, we all know it"), ("tapkey b0", "The tune is mine here"),
    ("tapkey b1", "G has the tune here"), ("tapkey b5", "Here: Pancake, not G's tune")), stay, crew("your yarn, and what I say back", "Here the tune is mine"), mischief("How far we stray", "How much of each 2 bars"),
    "expect bed 0", "expect yarn 0", "expect yours 0", "expect toy 0")
add("caught, or he is in bed: nobody learns", "wait 1200", "listen", "tap SEQ", W, "expect caught 1", ask, cards(("tapkey w3", "caught. We don't learn")), stay, "tap SEQ", W,
    "tapkey b1", W, ask, cards(("tapkey w3", "resting, so no answer")), stay, "expect yours 0")
LOOP = share_test.sysex(0, open(os.path.join(ROOT, "site/examples/warm.zoomies"), "rb").read()) + ["wait 300", "expect engine 0"]
add("a tune from before: the words it had", "wait 1200", "listen", LOOP, ask, cards(("tapkey w3", "and stay for a while. Throw a few, then stop: I throw them back!"),
    ("tap SEQ", "Keeps this loop, just so."), ("tapkey b0", "No me, no bass"), ("tapkey b1", "I'm the tune!")), stay,
    mischief("How often the boys knock notes about", "all 32 steps"), crew("the tune, and your yarn", "the bass."), "expect engine 0", "expect yarn 0", "expect caught 0")
throw = ["tapkey w2", "wait 270", "tapkey w4", "wait 150", "tapkey w3", "wait 390", "tapkey w6"]
add("three or more are learned, by the next phrase", "wait 3000", throw, "wait 1700", "expect answer 1", "wait 16000", "expect yours 4", "tap ARP", "wait 300", "expect yours 0")
add("two are only answered", "wait 3000", "tapkey w2", "wait 270", "tapkey w4", "wait 1700", "expect answer 1", "wait 16000", "expect yours 0")
add("a catch before then, and it is forgotten", "wait 3000", throw, "wait 1700", "expect answer 1", "tap SEQ", "wait 16000", "expect yours 0", "tap SEQ", "wait 17000", "expect yours 0")

with ThreadPoolExecutor(os.cpu_count() or 4) as pool:
    for name, n, bad in pool.map(lambda a: script(*a), jobs):
        checks += n
        fails += ["%s: %s" % (name, b) for b in bad]

    # the same minute twice
    ask = ["wait 1200", "tap SAVE", W, "tapkey w0", W, "tap HOME", "wait 500", "out"]
    asked = list(ask)
    for page in (0, BOXES, BAND):
        asked += [x for x in go(page) if not x.startswith("expect")] + ["press GLO"]
        for touch, _ in [("turn K%d 7" % k, 0) for k in (1, 2, 3, 4)] + every() + [("tapkey w%d" % k, 0) for k in range(16)]:
            asked += [touch, "wait 40"]
        asked += ["press HOME", "wait 2500", "release HOME", "press ARP", "wait 900", "release ARP", "press PLAY", "wait 1500", "release PLAY", "press SEL",
                  "wait 1500", "release SEL", "key w0 down", "wait 1300", "key w0 up", "release GLO", W, "tap GLO", W, "tap HOME", W]
        if page == 0:
            asked += ["tap HOME", W]     # (HOME from the room is MISCHIEF)
    end = ["out", "expect_no_out USB FC 00 00"] + state()
    b = run(asked + end)
    ms = int(re.search(r"(\d+) ms simulated", b)[1])
    first = int(re.search(r"(\d+) ms simulated", run(ask))[1])
    a = run(ask + ["wait %d" % (ms - first)] + end)
    c = run(ask + ["tapkey w3", "wait %d" % (ms - first - 90)] + end)    # and one note really thrown must show
checks += 3
if notes(c)[:200] == notes(a)[:200]:
    fails.append("the comparison is blind: a note thrown in made no difference")
na, nb, sa, sb = notes(a), notes(b), read(a), read(b)
same = min(len(na), len(nb))
if same < 200 or abs(len(na) - len(nb)) > 4 or na[:same] != nb[:same]:
    fails.append("asked about everything, and other notes went out (%d and %d)" % (len(na), len(nb)))
if len(sa) != len(STATE) or sa != sb:
    fails.append("asked about everything, and this changed: " + ", ".join("%s %s to %s" % (k, sa.get(k), sb.get(k)) for k in STATE if sa.get(k) != sb.get(k)))
for f in fails:
    print("FAIL", f)
print("help: %d checks in %d scripts; %d s asked about everything, the same %d MIDI messages and the same state as without"
      % (checks, len(jobs), (ms - first) // 1000, same))
sys.exit(bool(fails))
