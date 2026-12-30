#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""The website's example creations, made the way a player makes one: Zoomies in the simulator, its own knobs and buttons, and
the file read back over its own USB protocol. The same recipe gives the same file, byte for byte.

    ./build.sh --host && python3 site/make_examples.py            # writes site/examples/ (needs Pillow, for the pictures)
    python3 site/make_examples.py --check                         # makes them again elsewhere, and compares the creations
"""
import io
import json
import sys
import tempfile
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
sys.path.insert(0, str(ROOT / "tests"))
import share_test as fm1  # noqa: E402  (one FM-1 in the simulator, over USB)

OUT = ROOT / "site" / "examples"
FIRST = "SLEEPY FUZZY HUNGRY SNEAKY GRUMPY TINY CHONKY DIZZY COZY FERAL VELVET MOONLIT SPICY WOBBLY FANCY HAUNTED".split()       # app/app.c title()
THEN = "MITTENS BISCUIT WHISKERS SOCKS NOODLE PICKLE TOEBEANS LOAF GOBLIN DUMPLING WAFFLE BLANKET SARDINE MUFFIN THUNDER PUDDLE".split()
KNOB = {"ALGORITHM": 1, "PRESETS": 2, "KNOB 1": 3, "KNOB 2": 4, "KNOB 3": 5, "KNOB 4": 6}
# turns: how far round PRESETS the vibe is. Its name is what Zoomies calls it
RECIPES = {
    "calm": {"mood": "Calm", "room": "RAINY WINDOW", "who": "G_PEEK",
             "line": "Rain on the glass and nobody going anywhere. Turn KNOB 4 up and let it drip.", "vibe": 6,
             "did": [("turn", "ALGORITHM", -6), ("tap", "ARP"), ("tap", "ARP"), ("turn", "KNOB 4", 10)]},
    "warm": {"mood": "Warm", "room": "SUNBEAM", "who": "PANCAKE_PEEK",
             "line": "A patch of sun on the floor. Throw one ball of yarn, then lie down.", "vibe": 3,
             "did": [("tap", "ARP"), ("turn", "KNOB 1", -6), ("turn", "KNOB 4", 6)]},
    "playful": {"mood": "Playful", "room": "UNDER THE SOFA", "who": "ZED_PEEK",
                "line": "This one is caught, so it stays just as it is. Press SEQ to let it go, then watch the boys.", "vibe": 8, "turns": 5,
                "did": [("tap", "ARP"), ("tap", "ARP"), ("tap", "ARP"), ("turn", "ALGORITHM", 10), ("yarn", 4), ("yarn", 9),
                        ("yarn", 13), ("tap", "SEQ")]},
    "wild": {"mood": "Wild", "room": "LASER POINTER", "who": "PICKLES_PEEK",
             "line": "Nobody's in charge. Press REC and hold on to something.", "vibe": 7,
             "did": [("tap", "ARP"), ("turn", "ALGORITHM", 24), ("turn", "KNOB 2", 10)]},
}


def make(slug, into):
    fm1.OUT = into / "sim"
    z, r = fm1.Zoomies(slug), RECIPES[slug]
    for _ in range(r.get("turns", r["vibe"])):
        z.link.cmd(f"turn {KNOB['PRESETS']} 1")
        z.wait(400)
    z.wait(4000)
    for what, which, *n in r["did"]:
        if what == "turn":
            z.link.cmd(f"turn {KNOB[which]} {n[0]}")
        elif what == "tap":
            z.button(which)
        else:
            z.white(which)
        z.wait(700)
    z.wait(4000)
    if z.get("vibe") != r["vibe"]:
        raise SystemExit(f"{slug}: it is in another vibe")
    name = z.get("name")
    creation = z.c.read(0)
    z.link.cmd(f"shot {slug}.png")
    z.link.close()
    return creation, f"{FIRST[name & 15]} {THEN[name >> 4]}", (into / "sim" / slug / f"{slug}.png").read_bytes()


def main():
    fm1.buttons()
    with tempfile.TemporaryDirectory() as t, ThreadPoolExecutor() as pool:
        made = dict(zip(RECIPES, pool.map(lambda s: make(s, Path(t)), RECIPES)))
    if "--check" in sys.argv:
        off = [s for s, (c, *_) in made.items() if (OUT / f"{s}.zoomies").read_bytes() != c]
        print(f"examples: {'NOT what their recipes make: ' + ', '.join(off) if off else 'as their recipes make them'}")
        return bool(off)
    OUT.mkdir(exist_ok=True)
    for slug, (creation, _, picture) in made.items():
        (OUT / f"{slug}.zoomies").write_bytes(creation)
        from PIL import Image
        Image.open(io.BytesIO(picture)).convert("RGB").save(OUT / f"{slug}.png", optimize=True)     # (the simulator's are not packed)
    (OUT / "examples.json").write_text(json.dumps([{"slug": s, "name": made[s][1], "vibe": r["room"], "who": r["who"], "mood": r["mood"], "line": r["line"]} for s, r in RECIPES.items()],
                                                  indent=2) + "\n")
    return 0


if __name__ == "__main__":
    sys.exit(main())
