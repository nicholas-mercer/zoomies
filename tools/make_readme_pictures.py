#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The README's pictures, filmed in the simulator, and the site's card. Needs Pillow. Run it again when the screen changes.

    ./build.sh --host && ./build.sh --web && python3 site/build.py && python3 tools/make_readme_pictures.py     # -> docs/img/readme/
"""
import shutil
import subprocess
import tempfile
from pathlib import Path

from PIL import Image

ROOT = Path(__file__).resolve().parents[1]
OUT = ROOT / "docs" / "img" / "readme"
STEP = 80                                         # ms a frame


def play(script, into):
    f = into / "script.txt"
    f.write_text("\n".join(script) + "\n")
    subprocess.run([ROOT / "app/build/host/zoomies_host", f, into], check=True, capture_output=True)


def film(into):
    """yarn, more yarn, and then somebody wakes the dog"""
    script, n = ["wait 9000"], 0
    for do, ms in ((None, 1200), ("tapkey w4", 900), ("tapkey w9", 900), ("tapkey w12", 1300), ("tap REC", 7000)):
        script += [do] if do else []
        for _ in range(ms // STEP):
            script += [f"shot f{n:03}.png", f"wait {STEP}"]
            n += 1
    play(script, into)
    frames = [Image.open(into / f"f{i:03}.png").convert("RGB") for i in range(n)]
    some = Image.new("RGB", (240 * 8, 240))       # one palette for all of it, so that nothing flickers
    for i in range(8):
        some.paste(frames[(2 * i + 1) * n // 16], (240 * i, 0))
    colours = some.quantize(128, dither=0)
    frames = [f.quantize(palette=colours, dither=0) for f in frames]
    frames[0].save(OUT / "playing.gif", save_all=True, append_images=frames[1:], duration=STEP, loop=0, optimize=True)


def vibes(into):
    script = ["wait 9500"]
    for i in range(8):
        script += [f"shot v{i}.png", "turn PRESET 1", "wait 4600"]
    play(script, into)
    gap = 12
    sheet = Image.new("RGB", (4 * 240 + 3 * gap, 2 * 240 + gap), (8, 12, 26))
    for i in range(8):
        sheet.paste(Image.open(into / f"v{i}.png").convert("RGB"), (i % 4 * (240 + gap), i // 4 * (240 + gap)))
    sheet.quantize(128, dither=0).save(OUT / "vibes.png", optimize=True)


if __name__ == "__main__":
    OUT.mkdir(parents=True, exist_ok=True)
    with tempfile.TemporaryDirectory() as t:
        film(Path(t))
        vibes(Path(t))
    shutil.copy(ROOT / "app/build/site/img/card.png", OUT / "card.png")
    for f in sorted(OUT.iterdir()):
        print(f"{f.relative_to(ROOT)}: {f.stat().st_size // 1000} KB")
