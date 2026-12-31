# SPDX-License-Identifier: GPL-3.0-only
"""What Zoomies' numbers mean, in words. The FM-1 gives each number's name, group, unit and range itself (app/load.h); this adds what it can't say.

To add one: a line in KNOWN, by the group and name the firmware uses. A number that isn't here is still shown, as "not explained here".
The long version of all of it: docs/performance/README.md, "What the numbers mean"."""
from . import S

# how a number behaves
SMOOTHED, STATE, TOTAL, PEAK, AVERAGE = "smoothed", "right now", "counted", "highest", "average"
SINCE = "since switched on"
HERE = "since this place was turned to"

ANY = None                               # any name in that group: the places
KNOWN = {
    ("The FM-1", "Load now"): (SMOOTHED, "over 0.1 s", "An average over some 16 blocks. The first core's work on a block of sound, waiting for the second core included, as a share of the 5.8 ms a block lasts. One slow block hardly shows."),
    ("The FM-1", "Notes at once"): (STATE, "", "How many notes may sound at once. The guard takes one away when the load is over 88%, down to three, and gives it back when there's been room (under 65%) for a while."),
    ("The FM-1", "Times a note had to go"): (TOTAL, SINCE, "How often the guard took a note away. Above 0 means it was tight, even with nothing late."),
    ("The FM-1", "Cores"): (STATE, "", "2, or 1 when the second one is off. One that failed once stays off until the FM-1 is switched off."),
    ("The FM-1", "Second core off because"): (STATE, "", "Why the second core is off, if it is."),
    ("The FM-1", "What plays"): (STATE, "", "Which engine this build has."),
    ("The FM-1", "Saved boxes"): (STATE, "", "How it found its sixteen boxes. \"None found\": it can't tell whether there ever were any. \"Can't be read\": the household remembers that some were packed. It doesn't notice when it had to fall back on the save before the last."),
    ("The FM-1", "Boxes that can't be read"): (STATE, "", "Boxes with something in them that this Zoomies can't open. They are left as they are, and aren't in a backup as creations."),
    (S.HIGHEST, ANY): (PEAK, SINCE, "The highest the smoothed load has been in this place, without the place's first second. Over 88% the guard acts: that is this firmware's own line, not a mark for good or bad."),
    (S.LATE, ANY): (TOTAL, SINCE, "Blocks still being worked out when they should have been playing, without the first second. One is counted however many were lost. Not every late block is heard, and not every click is one."),
    ("This vibe, longest block", ANY): (PEAK, HERE, "Each stage's worst is from its own worst block, so they don't add up."),
    ("This vibe, on average", ANY): (AVERAGE, "over some 6 s", "Where the time in a block goes."),
    ("Longest block (5805 us is late)", ANY): (PEAK, SINCE, "Not smoothed. Over 5805 us is late."),
    ("Room", ANY): (STATE, "", "How much of each stack has never been used, and how many requests from a computer were missed."),
    (S.WHEN, ANY): (TOTAL, SINCE, "Every late block, by what was going on. When, not why."),
    (S.LEFT_OUT, ANY): (TOTAL, SINCE, "Blocks nobody was asked for because interrupts were off: an old one was played again."),
    ("Saving", ANY): (TOTAL, SINCE, "How often it saved, the longest save, and the longest from one block to the next."),
    ("Only in this demo", ANY): (STATE, "", "Made up, and in no firmware. It is here so that changing a number can be tried."),
}
UNKNOWN = ("not known", "", "Not explained here. The name and range are the firmware's own words.")
READ_ONLY = 1


def about(p):
    """a parameter -> (how it behaves, over what, words)"""
    return KNOWN.get((p["group"], p["name"])) or KNOWN.get((p["group"], ANY)) or UNKNOWN


def shown(p, v):
    """a value in words. None: it was never read, which is not 0"""
    if v is None:
        return "not read"
    labels = p.get("labels") or []
    k = v - (p.get("min") or 0)
    return labels[k] if 0 <= k < len(labels) else f"{v}{' ' if p.get('unit') and p['unit'] != '%' else ''}{p.get('unit') or ''}"


def range_of(p):
    labels = p.get("labels") or []
    return " / ".join(labels) if labels else f"{p.get('min', '?')} to {p.get('max', '?')}"


def writable(p):
    return not p.get("flags", READ_ONLY) & READ_ONLY
