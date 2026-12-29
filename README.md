# Zoomies

Switch it on and it is already playing: a hook, bass and chords, knitted by three cats and a sleeping dog. You shape the
sound, add as much chaos as you like, and it arranges itself into a song, drop included. Match your band's tempo and key, send
it through your pedals, or play other synths with it over USB MIDI.
Firmware for the M-VAVE FM-1. No music theory needed.

Keep the good ones in cardboard boxes, sixteen of them. Hold HOME to undo, and keep holding to start afresh.

Lost? Tap GLO twice and touch anything: a cat tells you what it does. Press it again to do it.

**Status: early.** It plays by itself, the knobs shape the sound, and there are eight vibes. It has only run in the
simulator and the browser so far, so please don't install it yet. [docs/PLAN.md](docs/PLAN.md) has the full design and
roadmap.

Starring G, Pancake, Zed and Mr. Pickles.

## Build

    git clone --recursive https://github.com/nicholas-mercer/zoomies
    ./tests/run_tests.sh      # the simulator and its tests: needs a C compiler, Python 3 and Pillow
    ./build.sh --web          # the browser version: first run base/tools/setup_toolchain.sh --only zig,fm1-reader

GitHub builds an unsigned FM-1 test package on every push ("Test and build"). Signed releases ("Build and attest firmware")
need the repository to be public.

## Licence and thanks

GPL-3.0-only. Built on [fm1-base](https://github.com/tidelands/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita, both MPL-2.0; `.github/workflows/release.yml` is
adapted from fm1-base's template and stays MPL-2.0. Not affiliated with M-VAVE.
