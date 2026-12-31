#!/usr/bin/env python3
# SPDX-License-Identifier: GPL-3.0-only
"""An experiment: PAWS ON in time with the music (docs/paws-in-time/README.md). It makes a copy of app/ with timed.h in it. app/ itself, and so the ordinary build, has none of it.
In the copy PULSE stands where WOBBLE is and SWELL where SHINE is, on the same keys; BLOOM and PUMP are as they were. It isn't a proposal for which key does what.

    python3 tools/timed/build.py --host          # the simulator: app/build/timed/app/build/host/zoomies_host
    python3 tools/timed/build.py --copy          # only the copy: app/build/timed/app
    python3 tools/timed/build.py                 # the FM-1: app/build/timed/zoomies-in-time-test.fwsc (needs what ./build.sh needs)
    python3 tools/timed/build.py --measuring     # the same, timing itself: zoomies-in-time-test-measuring.fwsc
"""
import shutil
import subprocess
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "tools"))
from measuring_build import commit, swap  # noqa: E402

OUT = ROOT / "app/build/timed"


def copy(to, measuring=False):
    """app/ with the experiment in it. Every line it changes has to be there exactly once, or it stops"""
    shutil.rmtree(to, ignore_errors=True)
    shutil.copytree(ROOT / "app", to, ignore=shutil.ignore_patterns("build", "tests"))
    shutil.copy(ROOT / "tools/timed/timed.h", to / "sound/timed.h")
    sound, play = to / "sound/sound.c", to / "play.h"
    swap(to / "sound/sound.h", "float snd_leaning(uint32_t what); ", """void snd_timed(uint32_t mask);           /* the experiment: which of them are in time, bits of LEAN_* */
void snd_where(uint32_t tick, float part, int playing);  /* .. and where the music is, before each snd_render: the audio interrupt's */
int snd_timed_state(uint32_t what);      /* for tests */
uint32_t snd_timed_to(void);
#define ZOOMIES_TIMED 1
float snd_leaning(uint32_t what); """)
    swap(sound, "static coef_t rise_c;", "static coef_t rise_c;\nstatic int timed_is(uint32_t i);\nstatic float timed_level(uint32_t i);\nstatic void timed_reset(void);")
    swap(sound, "        lean_want[i] = lean_[i] = 0.0f;", "        lean_want[i] = lean_[i] = 0.0f;\n    timed_reset();")
    swap(sound, "{ return what < NLEANS ? lean_[what] : 0.0f; }", "{ return what < NLEANS ? timed_is(what) ? timed_level(what) : lean_[what] : 0.0f; }")
    swap(sound, "float to = lean_want[i], at = lean_[i];", "float to = timed_is(i) ? 0.0f : lean_want[i], at = lean_[i];")
    swap(sound, "/* the macros, on top of where the detail controls were left */", '#include "timed.h"\n\n/* the macros, on top of where the detail controls were left */')
    swap(sound, "    leans();\n", "    leans();\n    timed_leans();\n")
    swap(play, "        snd_render(lr + 2u * i, SND_SUB, gain);", "        snd_where(mus.now ? mus.now - 1u : 0u, mus.now ? (float)play_frac * (1.0f / 65536.0f) : 0.0f, mus.playing);\n        snd_render(lr + 2u * i, SND_SUB, gain);")
    swap(play, "    snd_init();\n", "    snd_init();\n    snd_timed(1u << LEAN_WOBBLE | 1u << LEAN_SHINE);\n")
    swap(play, "static music_t mus;", '_Static_assert(MUS_TICKS == 24, "timed.h: a beat, and a bar of 16 steps");\nstatic music_t mus;')
    # what it says about itself: on the page, when it is asked, and to a computer
    swap(to / "ui/room.h", '{"WOBBLE", "SHINE", "BLOOM", "PUMP"}', '{"PULSE", "SWELL", "BLOOM", "PUMP"}')
    swap(to / "ui/help.h", '"WHITE 1 TO 4: WOBBLE", {"Hold: the sound sways, in", "and out of the dark. Further", "right: further. Let go: back", "to the knobs. Wheee!"}',
         '"WHITE 1 TO 4: PULSE", {"A test. Hold: it opens up on", "the beat, and shuts between.", "Further right: further. Let", "go: back to the knobs."}')
    swap(to / "ui/help.h", '"WHITE 5 TO 8: SHINE", {"Hold: it opens up, bright.", "Further right: brighter.", "Let go: back to where the", "knobs are. As it should be."}',
         '"WHITE 5 TO 8: SWELL", {"A test. Hold: it opens up", "until the next bar, and then", "stays open. Let go: back to", "where the knobs are."}')
    swap(to / "app.h", '#define APP_NAME "ZOOMIES"', f'#define APP_NAME "ZOOMIES"\n#define APP_COMPANION_EXTRAS "build=in-time{"-measuring" if measuring else ""};cores=2;commit={commit()}"')
    if measuring:                        # (tools/measuring_build.py's own two)
        swap(to / "measure.h", "#define ZOOMIES_MEASURE 0", "#define ZOOMIES_MEASURE 1")
        swap(to / "fm1.toml", "companion = true", "crash_history = true               # (marks the stacks)\ncompanion = true")
    return to


def main():
    if set(sys.argv[1:]) - {"--host", "--copy", "--measuring"}:
        raise SystemExit(__doc__)
    measuring, host = "--measuring" in sys.argv, "--host" in sys.argv
    app = copy(OUT / ("measuring" if measuring else "") / "app", measuring)
    if "--copy" in sys.argv:
        return
    subprocess.run([sys.executable, ROOT / "base/tools/build.py", app, *(["--host"] if host else [])], check=True)
    if host:
        print(app / "build/host/zoomies_host")
        return
    to = OUT / f"zoomies-in-time-test{'-measuring' if measuring else ''}.fwsc"
    shutil.copy(app / "build/zoomies.fwsc", to)
    print(to)


if __name__ == "__main__":
    main()
