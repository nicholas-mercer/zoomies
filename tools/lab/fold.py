#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""GROWL's fold, four ways, against the real thing: a saw or a triangle that only holds what fits, folded at 16 times the rate and brought down carefully.
What is on no multiple of the note (dB under all of it, below 16 kHz), and how bright it is (Hz), so that nothing can win by being dull. A few seconds. docs/sonic-character/SOUND.md.

  before      each sample to the next, as 1.4.0-beta1 did it
  twice       the same at twice the rate, with long, careful filters: better than an FM-1 could afford
  round       what we do: only the round part goes through the fold, and the edges go round it"""
from concurrent.futures import ProcessPoolExecutor

import numpy as np
from scipy import signal

import detect as d

FS, N, R = 44100, 44100, 16
DOWN = signal.firwin(1601, 18500, fs=FS * R, window=("kaiser", 10.0))
HALF = signal.firwin(255, 18500, fs=FS * 2, window=("kaiser", 8.0))
UNDER_16K = signal.firwin(401, 16000, fs=FS, window=("kaiser", 9.0))


def through(x, h, r=1):
    return signal.fftconvolve(x, h, "same")[::r]


def blep(t, dt):
    y = np.zeros_like(t)
    a, b = t < dt, t > 1 - dt
    u = t[a] / dt
    y[a] = u + u - u * u - 1
    u = (t[b] - 1) / dt
    y[b] = u * u + u + u + 1
    return y


def source(kind, f):
    ph = (np.arange(N) * f / FS) % 1
    return 0.62 * (0.7 * (2 * ph - 1 - blep(ph, f / FS)) if kind == "saw" else 1 - 4 * abs(ph - 0.5))


def fold(x, q):
    was = np.concatenate([[0], x[:-1]])
    dx, w = x - was, 2 * np.pi * q
    y = 0.5 * (np.sin(w * x) + np.sin(w * was))
    far = abs(dx) >= 0.004
    y[far] = (np.cos(w * was) - np.cos(w * x))[far] / w / dx[far]
    return y


def turns(growl):
    return 0.25 + 2.1 * growl * growl, 0.62 * min(1, growl * 3)


def real(kind, f, growl):
    q, m = turns(growl)
    t = np.arange(N * R) * f / (FS * R)
    x = 0.62 * (-1.4 / np.pi * sum(np.sin(2 * np.pi * k * t) / k for k in range(1, int(FS / 2 / f) + 1)) if kind == "saw" else 1 - 4 * abs(t % 1 - 0.5))
    return through((1 - m) * x + m * 0.7 * np.sin(2 * np.pi * q * x), DOWN, R)


def before(kind, f, growl):
    (q, m), x = turns(growl), source(kind, f)
    return (1 - m) * x + m * 0.7 * fold(x, q)


def twice(kind, f, growl):
    (q, m), x = turns(growl), source(kind, f)
    up = np.zeros(2 * N)
    up[::2] = x
    return (1 - m) * x + m * 0.7 * through(fold(2 * through(up, HALF), q), HALF, 2)


def round_part(kind, f, growl):
    (q, m), x = turns(growl), source(kind, f)
    c = 1 - np.exp(-2 * np.pi * np.clip(5 * f / FS, 0.012, 0.15))
    lp = signal.lfilter([c], [1, c - 1], x)
    return (1 - m) * x + m * (0.7 * fold(1.2 * lp, q) + 0.85 * (x - lp))


WAYS = {"real": real, "before": before, "twice": twice, "round": round_part}


def one(job):
    kind, growl, n = job
    f = 440 * 2 ** ((n - 69) / 12) * 1.0007
    row = []
    for name, way in WAYS.items():
        y = through(way(kind, f, growl), UNDER_16K)[4000:-4000]
        p = np.abs(np.fft.rfft(y * np.hanning(len(y)))) ** 2
        row.append(f"{name} {d.astray(y, f):6.1f} ({(p * np.fft.rfftfreq(len(y), 1 / FS)).sum() / p.sum():5.0f})")
    return f"{kind:9} GROWL {growl * 100:3.0f} note {n:3}   " + "   ".join(row)


if __name__ == "__main__":
    with ProcessPoolExecutor(6) as pool:
        print("\n".join(pool.map(one, [(k, g, n) for k in ("saw", "triangle") for g in (0.3, 0.6, 1.0) for n in (48, 60, 72, 84, 96)])))
