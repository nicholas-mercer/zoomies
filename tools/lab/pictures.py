# SPDX-License-Identifier: GPL-3.0-only
"""The lab's pictures. Every one of a kind has the same axes, so two of them can be laid side by side."""
import matplotlib

matplotlib.use("Agg")
import matplotlib.pyplot as plt  # noqa: E402
import numpy as np  # noqa: E402
from matplotlib.colors import LinearSegmentedColormap  # noqa: E402
from scipy import signal  # noqa: E402

FS = 44100
BLUE, ORANGE, AQUA, GREY = "#257de0", "#f47230", "#00b894", "#9a9a9a"
INK, SOFT = "#191919", "#666666"
SHADE = LinearSegmentedColormap.from_list("one", ["#ffffff", "#b9d6f7", "#257de0", "#0b2f5c"])
plt.rcParams.update({"font.family": "sans-serif", "font.size": 9, "text.color": INK, "axes.labelcolor": SOFT, "xtick.color": SOFT, "ytick.color": SOFT, "axes.edgecolor": "#d0d0d0",
                     "axes.spines.top": False, "axes.spines.right": False, "axes.grid": True, "grid.color": "#ececec", "grid.linewidth": 0.8, "axes.axisbelow": True})


def save(fig, out, name):
    fig.savefig(out / f"{name}.png", dpi=110, facecolor="white", bbox_inches="tight")
    plt.close(fig)


def place(out, i, name, t, r):
    secs = len(t.x) / FS
    fig, ax = plt.subplots(3, 1, figsize=(11, 6.4), sharex=True, gridspec_kw={"height_ratios": [1.1, 2, 1.3], "hspace": 0.16})
    hop = FS // 50
    n = len(t.x) // hop
    m = t.x[:n * hop].mean(axis=1).reshape(n, hop)
    at = np.arange(n) * hop / FS
    ax[0].fill_between(at, m.min(axis=1), m.max(axis=1), color=BLUE, linewidth=0)
    ax[0].set(ylim=(-1, 1), yticks=(-1, 0, 1), ylabel="wave")
    f, s, p = signal.spectrogram(t.x.mean(axis=1), FS, nperseg=2048, noverlap=1024)
    ax[1].grid(False)
    ax[1].pcolormesh(s, f[1:], 10 * np.log10(p[1:] + 1e-14), cmap=SHADE, vmin=-110, vmax=-35, shading="auto", rasterized=True)
    ax[1].set(yscale="log", ylim=(40, 20000), ylabel="Hz")
    ax[1].set_yticks([50, 200, 1000, 5000, 20000], ["50", "200", "1k", "5k", "20k"])
    ax[1].minorticks_off()
    for row, (what, label) in enumerate((("bass", "G"), ("chord", "Mr. Pickles"), ("lead", "Pancake"), ("spark", "Zed"))):
        for e in t.events:
            if e[1] == what:
                ax[2].plot([e[0], e[0] + (e[4] if what != "chord" else 0.12)], [row, row], color=BLUE, linewidth=2 + 4 * e[3], solid_capstyle="butt")
    ax[2].set(ylim=(-0.6, 3.6), xlabel="seconds", xlim=(0, secs))
    ax[2].set_yticks(range(4), ["G", "Mr. Pickles", "Pancake", "Zed"])
    for a in ax:
        for q in t.when("rest"):
            a.axvline(q, color=INK, linewidth=1, linestyle=(0, (3, 3)))
        for q, _ in r["corners elsewhere"]:
            a.axvline(q, color=ORANGE, linewidth=1.5)
    ax[0].text(t.when("rest")[0], 1.02, " told to stop", va="bottom", color=SOFT)
    if r["corners elsewhere"]:
        ax[0].text(r["corners elsewhere"][0][0], 1.02, " a corner to look at", va="bottom", color=SOFT)
    ax[0].set_title(name, loc="left", color=INK, fontweight="bold")
    save(fig, out, f"place-{i}")


def everything(out, places, notes, folding):
    for i, (name, t, r) in enumerate(places):
        place(out, i, name, t, r)
    fig, ax = plt.subplots(figsize=(9, 3.6))
    ax.grid(False)
    a = np.array([r["octaves from 31 Hz, dB"] for _, _, r in places])
    ax.imshow(a, cmap=SHADE, vmin=-50, vmax=0, aspect="auto")
    for y in range(a.shape[0]):
        for x in range(a.shape[1]):
            ax.text(x, y, f"{a[y, x]:.0f}", ha="center", va="center", color="white" if a[y, x] > -22 else INK, fontsize=8)
    ax.set_yticks(range(len(places)), [p[0] for p in places])
    ax.set_xticks(range(10), ["31 Hz", "63", "125", "250", "500", "1k", "2k", "4k", "8k", "16k"])
    ax.set_title("each octave, dB under the whole", loc="left", color=INK, fontweight="bold")
    save(fig, out, "octaves")
    fig, axs = plt.subplots(3, 3, figsize=(11, 6.4), sharex=True, sharey=True, gridspec_kw={"hspace": 0.3, "wspace": 0.08})
    for k, (ax, (name, lines)) in enumerate(zip(axs.flat, notes)):
        for (secs, e), c in zip(lines, (BLUE, ORANGE, AQUA)):
            ax.plot(np.arange(len(e)) / 1000 - 0.1, 20 * np.log10(np.maximum(e, 1e-5)), color=c, linewidth=1.6, label=f"{secs} s")
        ax.set_title(name, loc="left", color=INK, fontsize=9)
        ax.set(ylim=(-70, 0), xlim=(-0.1, 3.5))
        if k == 0:
            ax.legend(frameon=False, loc="upper right", title="asked for", fontsize=8, title_fontsize=8)
    fig.supxlabel("seconds after it was asked for", color=SOFT, y=0.03)
    fig.supylabel("dBFS", color=SOFT, x=0.07)
    save(fig, out, "notes")
    fig, ax = plt.subplots(figsize=(9, 3.8))
    for (name, r), c in zip(folding.items(), (BLUE, ORANGE, AQUA, GREY)):
        x, y = list(r), list(r.values())
        ax.plot(x, y, color=c, linewidth=2, marker="o" if len(x) < 20 else None, markersize=5, linestyle="--" if c == GREY else "-", label=name)
    ax.set(xlabel="note (60 is middle C)", ylabel="dB on no multiple of the note")
    ax.legend(frameon=False, loc="upper left", bbox_to_anchor=(1.0, 1.0))
    save(fig, out, "folding")
