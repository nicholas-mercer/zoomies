#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""How far apart groups of clips are, measured with loudness taken out. apart.py GROUP=a.wav,b.wav GROUP=...

Two things are measured: tone (the balance of 24 bands, how noisy, how wide) and time (how often something starts, how sharply, how much is
near silence, how the level moves). The unit is how much one group's own clips differ from each other, so 1 is "no further than another seed
would be". It says whether two vibes differ in what it can measure. It can't say whether a difference is musical, or good. Needs numpy."""
import multiprocessing
import sys
import wave

import numpy as np

N, HOP = 2048, 512


def features(path):
    with wave.open(path) as w:
        rate = w.getframerate()
        x = np.frombuffer(w.readframes(w.getnframes()), "<i2").reshape(-1, 2).astype(float)
    x /= np.sqrt((x ** 2).mean()) + 1e-9
    mid, side = x.mean(1), (x[:, 0] - x[:, 1]) / 2
    at = np.arange(0, len(mid) - N, HOP)
    s = np.abs(np.fft.rfft(np.stack([mid[i:i + N] for i in at]) * np.hanning(N))) ** 2
    f = np.fft.rfftfreq(N, 1 / rate)
    edges = np.geomspace(40, 14000, 25)
    band = np.stack([s[:, (f >= a) & (f < b)].sum(1) if ((f >= a) & (f < b)).any() else s[:, np.argmin(abs(f - a))] for a, b in zip(edges, edges[1:])], 1)
    tone = 10 * np.log10(band.mean(0) + 1e-6)
    tone = np.maximum(tone - tone.max(), -60)
    flat = np.exp(np.log(s[:, 4:600] + 1e-9).mean(1)) / (s[:, 4:600].mean(1) + 1e-9)
    width = 10 * np.log10((side ** 2).mean() / (mid ** 2).mean() + 1e-6)
    level = 10 * np.log10(s.sum(1) + 1e-3)
    up = np.maximum(np.diff(np.log(band + 1e-1), axis=0), 0).mean(1)
    peaks = (up[1:-1] > up[:-2]) & (up[1:-1] >= up[2:]) & (up[1:-1] > up.mean() + up.std())
    secs = len(mid) / rate
    move = np.abs(np.fft.rfft((level - level.mean()) * np.hanning(len(level)))) ** 2
    mf = np.fft.rfftfreq(len(level), HOP / rate)
    me = np.geomspace(0.4, 16, 7)
    moves = [10 * np.log10(move[(mf >= a) & (mf < b)].sum() / move.sum() + 1e-4) for a, b in zip(me, me[1:])]
    centre = np.log2((s * f).sum(1) / (s.sum(1) + 1e-9) + 1)
    return (np.r_[tone / 3, 10 * np.log10(flat.mean() + 1e-6), width, 12 * centre.mean()],
            np.r_[peaks.sum() / secs * 2, 20 * up[1:-1][peaks].mean() if peaks.any() else 0, 40 * (level < np.percentile(level, 95) - 25).mean(), level.std(), moves, 6 * centre.std()])


def main():
    groups = {}
    with multiprocessing.Pool(6) as pool:
        for a in sys.argv[1:]:
            name, files = a.split("=", 1)
            groups[name] = pool.map(features, files.split(","))
    names = list(groups)
    out = {}
    for k, what in enumerate(("tone", "time")):
        data = {n: np.stack([f[k] for f in groups[n]]) for n in names}
        own = np.sqrt(np.mean([d.var(0, ddof=1) for d in data.values()], 0)) + 0.5
        size = data[names[0]].shape[1] ** 0.5
        far = lambda a, b, own=own, size=size: np.linalg.norm((a - b) / own) / size
        out[what] = {(a, b): far(data[a].mean(0), data[b].mean(0)) for a in names for b in names}
        out[what + "_"] = (data, far)
    print("| tone / time | " + " | ".join(names) + " |\n|" + " --- |" * (len(names) + 1))
    for a in names:
        print(f"| {a} | " + " | ".join("" if a == b else f"{out['tone'][a, b]:.1f} / {out['time'][a, b]:.1f}" for b in names) + " |")
    right = total = 0
    wrong = []
    for n in names:                      # whose is it? Each clip against the others, itself left out
        for i in range(len(groups[n])):
            def d(m):
                t = 0
                for what in ("tone_", "time_"):
                    data, far = out[what]
                    rest = data[m] if m != n else np.delete(data[m], i, 0)
                    t += far(data[n][i], rest.mean(0)) ** 2
                return t
            guess = min(names, key=d)
            right += guess == n
            total += 1
            if guess != n:
                wrong.append(f"{n} taken for {guess}")
    print(f"\n{right} of {total} clips are nearest to their own group" + (": " + "; ".join(wrong) if wrong else "") + ".")


if __name__ == "__main__":
    main()
