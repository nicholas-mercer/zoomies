#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The few things docs/movement-and-touch/BASELINE.md says of WIGGLE and TOUCH, each in a scene of its own: held, bare notes, where a fault can't hide behind a busy mix.

    python3 tools/feel/faults.py [MOVE TOUCH ...]          half a minute for (0, 0), the sound of 1.8.2-beta1, and each pair asked for. app/build/feel/faults.json

It says what was measured. That a detector would see a fault is shown first, on made-up ones."""
import json
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

import numpy as np
from scipy import signal

sys.path.insert(0, str(Path(__file__).parent))
from common import FS, OUT, PLACE, compile_, load, render  # noqa: E402
import detect as d  # noqa: E402

DARK = dict(p0=30, p1=20, p5=0, p6=0, p7=0, p9=0, p11=0, p12=0, p13=100, p14=100, p15=0)
HP = signal.butter(4, 2500, "high", fs=FS, output="sos")


def take(tool, **a):
    with tempfile.TemporaryDirectory() as t:
        return load(render(tool, Path(t) / "a.wav", dry=1, **a))


def tick(x, at, wide=0.06):
    """dB: the sharpest 3 ms of what is above 2.5 kHz in the `wide` seconds after `at`, against the usual in the quarter of a second before and after"""
    y = signal.sosfiltfilt(HP, x.mean(axis=1))
    n = int(0.003 * FS)
    e = np.sqrt(np.convolve(y ** 2, np.ones(n) / n, "same")) + 1e-7
    a, b = int(at * FS), int((at + wide) * FS)
    near = np.concatenate([e[a - FS // 4:a - n], e[b + n:b + FS // 4]])
    return float(20 * np.log10(e[a:b].max() / np.percentile(near, 95)))


def centroid(x, hop=256, n=1024):
    m = x.mean(axis=1)
    k = 1 + (len(m) - n) // hop
    p = np.abs(np.fft.rfft(m[np.arange(n)[None] + hop * np.arange(k)[:, None]] * np.hanning(n), axis=1)) ** 2
    f = np.fft.rfftfreq(n, 1 / FS)
    keep = f > 60
    return np.log2((p[:, keep] * f[keep]).sum(axis=1) / (p[:, keep].sum(axis=1) + 1e-12) + 1)


def where(job):
    """WHERE turned under a held note, AMOUNT all the way: from each stop to the next"""
    tool, v, speed = job
    moves = [(1.5, .1, .4), (2.5, .4, .6), (3.5, .6, .9), (4.5, .9, .1), (5.5, .1, .6)]
    x = take(tool, vibe=v, secs=7, p4=20, p8=10, p16=speed, p18=10, **DARK, say="0:knob:17:1:0,0.3:lead:52:0.8:9," + ",".join(f"{t}:knob:18:{b}:0" for t, _, b in moves))
    return max(tick(x, t) for t, _, _ in moves)


def above(x, hz, ms=12):
    """dB, every 6 ms: how loud what is above hz is"""
    y = signal.sosfiltfilt(signal.butter(4, hz, "high", fs=FS, output="sos"), x, axis=0)
    n = int(FS * ms / 1000)
    e = np.convolve((y ** 2).sum(axis=1), np.hanning(n) / np.hanning(n).sum(), "same")[::FS // 170]
    return 10 * np.log10(e + 1e-13)


def wiggle(job):
    """how far AMOUNT moves the brightness of a held note, WHERE at brightness: dB from least to most of what is above its fifth multiple"""
    tool, v, who, note, amount, knob = job
    say = lambda a: f"0:knob:17:{a}:0,0.3:{who}:{note}:0.8:4.5"  # noqa: E731
    more = {"p0": knob} if knob is not None else {}
    f = 4.5 * 440 * 2 ** ((note - 69) / 12)
    x, y = (above(take(tool, vibe=v, secs=5, p10=0, p16=66, p18=0, p13=100, p14=100, p24=80, p25=80, **more, say=say(a)), f)[170:765] for a in (amount, 0))
    q = x - y                                                        # (against the same note with none: what dies away by itself is no wiggle)
    return float(np.percentile(q, 97) - np.percentile(q, 3))


def cents(job):
    """how far the pitch goes either way, WHERE at pitch"""
    tool, v, amount = job
    x = take(tool, vibe=v, secs=4, p16=66, p18=30, p4=0, p8=0, **DARK, say=f"0:knob:17:{amount}:0,0.3:lead:69:0.8:3.6")[:, 0]
    z = signal.hilbert(signal.sosfiltfilt(signal.butter(3, [380, 500], "band", fs=FS, output="sos"), x))
    f = np.diff(np.unwrap(np.angle(z))) * FS / 2 / np.pi
    f = np.convolve(f, np.ones(1500) / 1500, "valid")[int(1.5 * FS):int(3.6 * FS)]
    return float(600 * np.log2(np.percentile(f, 99) / np.percentile(f, 1)))


def bite(job):
    """what SNAP adds that can be heard: the loudest moment of what is above 2 kHz in a note, SNAP at 80 against 0, dB, with SOFT at some place"""
    tool, v, soft = job
    e = [above(take(tool, vibe=v, secs=4, p10=0, p12=soft, p13=60, p14=60, say=f"0:knob:15:{snap}:0,0.6:lead:60:0.9:2"), 2000).max() for snap in (0, 0.8)]
    return float(e[1] - e[0])


def step(job):
    """how clean a fast wiggle is: what is on neither a multiple of the note nor within 60 Hz of one, dB. Moving in steps would put lines 1378 Hz away"""
    tool, v, where_, speed = job
    x = take(tool, vibe=v, secs=3, p4=33, p8=0 if where_ != 60 else 30, p16=speed, p18=where_, p0=100, p5=0, p6=0, p7=0, p9=0, p11=0, p13=100, p14=100, p15=0, say="0:knob:17:1:0,0.3:lead:45:0.8:3")[int(FS):int(2.9 * FS), 0]
    f0 = 110.0
    p = np.abs(np.fft.rfft(x * signal.windows.blackmanharris(len(x)))) ** 2
    f = np.arange(len(p)) * FS / len(x)
    off = np.abs(f - np.round(f / f0) * f0) > 50
    return float(10 * np.log10(p[off & (f > 60)].sum() / p.sum() + 1e-16))


def calibrate():
    t = np.arange(int(2 * FS)) / FS
    s = np.stack([0.2 * np.sin(2 * np.pi * 165 * t)] * 2, 1)
    c = s.copy()
    c[FS:] *= 0.9
    c[FS:] += 0.02
    f = 330 * 2 ** (0.2 / 12 * np.sin(2 * np.pi * 2 * t))
    return {"tick, nothing there": round(tick(s, 1.0), 1), "tick, a step of 0.02 put in": round(tick(c, 0.99), 1), "centroid of a sine an octave up": round(float(np.median(centroid(np.stack([np.sin(2 * np.pi * 880 * t)] * 2, 1))) - np.median(centroid(np.stack([np.sin(2 * np.pi * 440 * t)] * 2, 1)))), 2), "f": float(f[0])}


def main():
    pairs = [(0, 0)] + [(int(a), int(b)) for a, b in zip(sys.argv[1::2], sys.argv[2::2])]
    cal = calibrate()
    print("the measures:", {k: v for k, v in cal.items() if k != "f"})
    if cal["tick, nothing there"] > 3 or cal["tick, a step of 0.02 put in"] < 15 or abs(cal["centroid of a sine an octave up"] - 1) > 0.1:
        return print("WRONG: a measure doesn't work") or 1
    all_ = {}
    for m, t in pairs:
        tool = compile_(m, t)
        with ThreadPoolExecutor(6) as pool:
            go = lambda fn, jobs: list(pool.map(fn, [(tool, *j) for j in jobs]))  # noqa: E731, B023
            r = {"WHERE turned under a held note: sharpest tick, dB over what is usual": go(where, [(v, 40) for v in range(9)])}
            for who, note in (("lead", 60), ("spark", 79)):
                for amount in (0.25, 0.5, 1):
                    r[f"brightness wiggle, {who} {note}, AMOUNT {int(amount * 100)}: dB"] = go(wiggle, [(v, who, note, amount, None) for v in range(9)])
            r["the same, lead 60, BRIGHT 85, AMOUNT 50"] = go(wiggle, [(v, "lead", 60, 0.5, 85) for v in range(9)])
            r["pitch wiggle at AMOUNT 10 20 30 50 75 100 (SUNBEAM): cents either way"] = go(cents, [(3, a) for a in (.1, .2, .3, .5, .75, 1)])
            for soft in (0, 25, 50, 75, 100):
                r[f"what SNAP 80 adds, SOFT {soft}: dB"] = go(bite, [(v, soft) for v in range(9)])
            r["fast wiggle, brightness, growl, shape (LASER POINTER): off the note, dB"] = go(step, [(7, w, 100) for w in (0, 60, 90)]) + go(step, [(7, 0, 0)])
        all_[f"{m}{t}"] = r
        print(f"\nmove {m}, touch {t}\n{'':78}" + " ".join(f"{p.split()[-1][:7]:>7}" for p in PLACE))
        for k, q in r.items():
            print(f"{k:78}" + " ".join(f"{x:7.2f}" for x in q))
    (OUT / "faults.json").write_text(json.dumps(all_, indent=1))
    return 0


if __name__ == "__main__":
    sys.exit(main())
