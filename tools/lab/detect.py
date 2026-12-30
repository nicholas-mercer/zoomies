# SPDX-License-Identifier: GPL-3.0-only
"""What can be measured in a sound, and proof that each measure finds what it is for and leaves alone what only looks like it (calibrate).

A measure is not a judgement: loud, dark, silent and rough can all be right. What a number must not be is in lab.py."""
import wave

import numpy as np
from scipy import signal

FS = 44100


def load(path):
    """-> float frames x 2. 24 bits, as sound.c made it"""
    with wave.open(str(path)) as w:
        raw = np.frombuffer(w.readframes(w.getnframes()), np.uint8)
        if w.getsampwidth() == 3:
            b = raw.reshape(-1, 3).astype(np.int32)
            x = (b[:, 0] | b[:, 1] << 8 | b[:, 2] << 16) << 8 >> 8
            return x.reshape(-1, 2) / 8388608.0
        return raw.view("<i2").reshape(-1, 2) / 32768.0


def db(x, floor=1e-12):
    return 20 * np.log10(np.maximum(np.abs(x), floor))


def rms(x):
    return float(np.sqrt(np.mean(np.square(x)))) if len(x) else 0.0


def true_peak(x):
    """between the samples too: the wave drawn 8 times as finely, by a band-limited filter"""
    y = x if x.ndim == 2 else x[:, None]
    return max(float(np.max(np.abs(signal.resample_poly(y[:, k], 8, 1, window=("kaiser", 9.0))))) for k in range(y.shape[1]))


def dc(x):
    """the most any second leans to one side, either ear"""
    y = x if x.ndim == 2 else x[:, None]
    n = max(len(y) // FS, 1)
    return float(np.max(np.abs([y[i * FS:(i + 1) * FS].mean(axis=0) for i in range(n)])))


def silences(x, least=1.0, under=-66.0):
    """[(from, to)] in seconds: 20 ms at a time, both ears"""
    m = np.abs(x).max(axis=1) if x.ndim == 2 else np.abs(x)
    hop = FS // 50
    low = np.array([db(m[i:i + hop].max()) < under for i in range(0, len(m) - hop, hop)])
    out, start = [], None
    for i, q in enumerate(np.append(low, False)):
        if q and start is None:
            start = i
        elif not q and start is not None:
            if (i - start) / 50 >= least:
                out.append((start / 50, i / 50))
            start = None
    return out


def jumps(x, events=(), ratio=4.0, least=0.004):
    """sudden corners in the wave: [(second, how many times the biggest nearby, at an event?)]. A saw has corners all the time and is compared with its own; a note's
    start is allowed one, so whatever is within 2 ms before to 15 ms after an event is said to be that, and isn't suspected"""
    corner = np.abs(np.diff(x, 2, axis=0))
    corner = corner.max(axis=1) if x.ndim == 2 else corner             # (either ear: in both together one that only one hears can be lost)
    hop = FS // 200
    n = len(corner) // hop
    if n < 40:
        return []
    top = corner[:n * hop].reshape(n, hop).max(axis=1)
    around = np.array([max(top[max(i - 14, 0):max(i - 1, 0)].max(initial=0), top[i + 2:i + 15].max(initial=0)) for i in range(n)])
    out = []
    ev = np.sort(np.asarray(events, float))
    for i in np.nonzero((top > least) & (top > ratio * np.maximum(around, 1e-5)))[0]:
        t = (i * hop + int(np.argmax(corner[i * hop:(i + 1) * hop]))) / FS
        k = np.searchsorted(ev, t + 0.002)
        out.append((float(t), float(top[i] / max(around[i], 1e-5)), bool(k and t - ev[k - 1] < 0.015)))
    return out


def pitch(x, near):
    """Hz, within a semitone or so of near: the peak of a long, well-windowed spectrum"""
    n = len(x)
    s = np.abs(np.fft.rfft(x * signal.windows.blackmanharris(n), 4 * n))
    lo, hi = (int(near * f * 4 * n / FS) for f in (0.94, 1.06))
    k = lo + int(np.argmax(s[lo:hi]))
    a, b, c = np.log(s[k - 1:k + 2] + 1e-20)
    return (k + 0.5 * (a - c) / (a - 2 * b + c)) * FS / (4 * n)


def astray(x, near):
    """dB: what is not on a multiple of the note, against all of it. For one steady note with nothing noisy on it: there, what is astray has folded back
    from above what the rate can hold. How bright it is doesn't count"""
    n = len(x)
    f = pitch(x, near)
    p = np.abs(np.fft.rfft(x * signal.windows.blackmanharris(n))) ** 2
    at = np.arange(len(p)) * FS / n
    off = np.abs(at - np.round(at / f) * f) > max(12.0, 8 * FS / n)
    return float(10 * np.log10(p[off & (at > 30)].sum() / p.sum() + 1e-16))


def octaves(x):
    """dB under the whole, an octave at a time from 31 Hz"""
    m = x.mean(axis=1) if x.ndim == 2 else x
    f, p = signal.welch(m, FS, nperseg=8192)
    whole = p.sum() + 1e-30
    edges = [22, 44, 88, 177, 355, 710, 1420, 2840, 5680, 11360, 22050]
    return [round(float(10 * np.log10(p[(f >= a) & (f < b)].sum() / whole + 1e-12)), 1) for a, b in zip(edges, edges[1:])]


def ears(x):
    """how alike the two are (1: mono), and how many dB one loudspeaker loses"""
    l, r = x[:, 0], x[:, 1]
    both = np.sqrt((np.mean(l ** 2) + np.mean(r ** 2)) / 2)
    return float(np.mean(l * r) / (rms(l) * rms(r) + 1e-20)), float(db(rms((l + r) / 2)) - db(both))


def envelope(x):
    """the loudest in each millisecond. (44.1 frames of them: 44 would be a millisecond out after half a second)"""
    m = np.abs(x).max(axis=1) if x.ndim == 2 else np.abs(x)
    n = int(len(m) * 1000 / FS)
    return np.maximum.reduceat(m, (np.arange(n) * FS / 1000).astype(int))


def onset(x, after=0.0):
    """the second of the first sound past `after`: 1% of the loudest"""
    m = np.abs(x).max(axis=1) if x.ndim == 2 else np.abs(x)
    a = int(after * FS)
    return (a + int(np.argmax(m[a:] > 0.01 * m[a:].max()))) / FS


def calibrate():
    """-> [(what, ok, detail)]"""
    t = np.arange(2 * FS) / FS
    out = []

    def says(what, ok, detail):
        out.append((what, bool(ok), detail))

    q = np.sin(2 * np.pi * FS / 4 * t + np.pi / 4) * 0.5             # every sample at 0.707 of the top: the peak is between them
    says("true peak sees between the samples", abs(true_peak(q[2000:-2000] * 1.0) - 0.5) < 0.012 and np.abs(q).max() < 0.36, f"0.5 is really there; samples say {np.abs(q).max():.3f}, this says {true_peak(q):.3f}")
    s = 0.3 * np.sin(2 * np.pi * 220 * t)
    says("an offset is found", abs(dc(s + 0.02) - 0.02) < 1e-3, f"0.020 put in, {dc(s + 0.02):.4f} found")
    says("a low note is no offset", dc(0.3 * np.sin(2 * np.pi * 41.3 * t)) < 2e-3, f"{dc(0.3 * np.sin(2 * np.pi * 41.3 * t)):.5f}")
    h = s.copy()
    h[FS // 2:FS // 2 + int(1.2 * FS)] = 0
    got = silences(h)
    says("a hole is found where it is", len(got) == 1 and abs(got[0][0] - 0.5) < 0.03 and abs(got[0][1] - 1.7) < 0.03, str(got))
    says("a quiet note is no hole", not silences(s * 0.005), "at -56 dB")
    c = s.copy()
    c[50000:] += 0.05
    j = jumps(c)
    says("a click is found where it is", len(j) == 1 and abs(j[0][0] - 50000 / FS) < 1e-3 and not j[0][2], str(j[:2]))
    j = jumps(c, [49900 / FS])
    says("the same at a note's start is not suspected", len(j) == 1 and j[0][2], str(j[:2]))
    one = np.stack([s, s], 1)
    one[50000:, 0] += 0.05
    one[50000:, 1] -= 0.05
    says("a click that the two ears together would hide", len(d_ := jumps(one)) == 1, str(d_[:1]))
    ph = (55 * t) % 1
    says("a low saw's corners are not clicks", not jumps(0.4 * (2 * ph - 1)), "55 Hz, a jump each time round")
    f = 440 * 2 ** (5.3 / 1200)
    says("pitch, to a twentieth of a cent", abs(1200 * np.log2(pitch(np.sin(2 * np.pi * f * t), 440) / 440) - 5.3) < 0.05, f"5.3 cents put in, {1200 * np.log2(pitch(np.sin(2 * np.pi * f * t), 440) / 440):.2f} found")
    f = 1864.66
    naive = 2 * ((f * t) % 1) - 1
    clean = sum(np.sin(2 * np.pi * k * f * t) / k for k in range(1, int(FS / 2 / f) + 1)) * -2 / np.pi
    a, b = astray(naive, f), astray(clean, f)
    says("folding back is found", a > -25, f"a saw made carelessly: {a:.1f} dB astray")
    says("being bright is not folding back", b < -80, f"the same saw, only what fits: {b:.1f} dB")
    d = clean * np.exp(-t * 3)
    says("nor is dying away", astray(d, f) < -55, f"{astray(d, f):.1f} dB")
    w = np.stack([s, -s], 1)
    says("two ears against each other", ears(w)[0] < -0.99 and ears(w)[1] < -60 and abs(ears(np.stack([s, s], 1))[1]) < 0.01, f"one speaker loses {-ears(w)[1]:.0f} dB")
    k = np.zeros(FS)
    k[12345:] = s[:FS - 12345]
    says("a start, to a millisecond", abs(onset(k) - 12345 / FS) < 1e-3, f"{onset(k) * FS - 12345:.0f} frames late")
    k = np.zeros(5 * FS)
    k[4 * FS:] = 0.5
    at = int(np.argmax(envelope(k) > 0.1))
    says("the envelope keeps time", abs(at - 4000) <= 1, f"4 s in, it says {at} ms")
    return out


if __name__ == "__main__":
    bad = 0
    for what, ok, detail in calibrate():
        bad += not ok
        print(("ok    " if ok else "WRONG ") + what + ": " + detail)
    raise SystemExit(bad != 0)
