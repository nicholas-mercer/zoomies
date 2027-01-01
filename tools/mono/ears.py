# SPDX-License-Identifier: GPL-3.0-only
"""What one loudspeaker has of a stereo clip, if it adds left and right. Nothing to install: tests/mono_test.py uses this as it is. docs/trust-and-share/MONO.md

The fold-down here is one and is written down: mono = (left + right) / 2, sample by sample, and nothing after it. That is what a browser does when it plays two channels
into one (Web Audio's "speakers" down-mix) and what most phones and single-speaker Bluetooth boxes do. It is NOT known to be what an FM-1's own loudspeaker does: the
firmware hands the chip left and right, and how the board joins them for its speaker is wiring nobody here has measured. So left alone and right alone are kept too.

Numbers here say what is lost. Only one of them is a verdict: GONE, when what is left is 40 dB or more under what went in. That is cancellation, whatever the taste.
A wide sound, or one whose two sides pull apart, loses a few dB and is not a fault by that alone."""
import math
import operator
import wave
from array import array

GONE = 40.0                              # dB: under this much left, nobody hears it beside anything else
SILENT = -90.0                           # dB: nothing went in, so nothing can be said


def read(path):
    """-> left, right (floats, 1.0 full), frames a second. 16 or 24 bits, two channels"""
    with wave.open(str(path)) as w:
        if w.getnchannels() != 2 or w.getsampwidth() not in (2, 3):
            raise ValueError(f"{path}: two channels of 16 or 24 bits, not {w.getnchannels()} of {8 * w.getsampwidth()}")
        raw, wide, rate = w.readframes(w.getnframes()), w.getsampwidth(), w.getframerate()
    if wide == 2:
        x, full = array("h", raw), 32768.0
    else:                                # (24 bits: the top byte carries the sign)
        x, full = array("i", (lo | mid << 8 | (hi - 256 * (hi > 127)) << 16 for lo, mid, hi in zip(raw[0::3], raw[1::3], raw[2::3]))), 8388608.0
    return array("d", (v / full for v in x[0::2])), array("d", (v / full for v in x[1::2])), rate


def fold(left, right):
    """the fold-down: (left + right) / 2"""
    return array("d", map(lambda a, b: (a + b) * 0.5, left, right))


def power(x):
    return sum(map(operator.mul, x, x)) / max(len(x), 1)


def db(p):
    return 10.0 * math.log10(max(p, 1e-14))


def numbers(left, right):
    """-> how alike the two sides are (1 the same, 0 nothing in common, -1 opposite), how many dB quieter the fold-down is than one side is on average, and how loud each is"""
    pl, pr, both = power(left), power(right), sum(map(operator.mul, left, right)) / max(len(left), 1)
    side = (pl + pr) / 2.0
    mono = (pl + pr + 2.0 * both) / 4.0  # (the power of (l + r) / 2, without making it)
    return {"alike": round(both / (math.sqrt(pl * pr) + 1e-20), 3), "mono loss dB": round(max(db(side) - db(mono), 0.0), 1), "left dB": round(db(pl), 1), "right dB": round(db(pr), 1),
            "mono dB": round(db(mono), 1), "stereo dB": round(db(side), 1)}


def verdict(n):
    """-> silent, gone or kept. Only this is a judgement; everything else is a number to listen beside"""
    return "silent" if n["stereo dB"] < SILENT else "gone" if n["mono loss dB"] >= GONE else "kept"


def write(path, chans, rate=44100):
    """16 bits, for listening to. One channel or two"""
    out = array("h", bytes(2 * len(chans) * len(chans[0])))
    for i, c in enumerate(chans):
        out[i::len(chans)] = array("h", (max(-32768, min(32767, round(v * 32767.0))) for v in c))
    with wave.open(str(path), "wb") as w:
        w.setnchannels(len(chans)), w.setsampwidth(2), w.setframerate(rate)
        w.writeframes(out.tobytes())
    return path


def fixtures(rate=44100, secs=2.0):
    """-> {name: (left, right, what ears.verdict must say)}: made here, the same every time. Without the first of them the check would prove nothing"""
    n, seed, a, b, tone = int(rate * secs), 12345, array("d"), array("d"), array("d")
    for i in range(n):
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        a.append((seed / 0x40000000 - 1.0) * 0.25)
        seed = (seed * 1103515245 + 12345) & 0x7FFFFFFF
        b.append((seed / 0x40000000 - 1.0) * 0.25)
        tone.append(0.25 * (2.0 * ((i * 220.0 / rate) % 1.0) - 1.0))
    return {"nearly cancelling: the right is the left upside down, but for a thousandth": (tone, array("d", (-0.999 * v for v in tone)), "gone"),
            "wide and sound: two noises with nothing in common": (a, b, "kept"),
            "opposite in part: the right has half of the left upside down": (array("d", map(lambda x, y: x - 0.5 * y, a, b)), array("d", map(lambda x, y: y - 0.5 * x, a, b)), "kept"),
            "one and the same on both sides": (tone, tone, "kept")}
