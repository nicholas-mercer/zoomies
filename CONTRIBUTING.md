# Joining in

The browser version is at <https://ifitfitsitsits.cc/play/>. Bug reports, better words, fixes, tests, and trying it on gear we don't have are all welcome. You don't need an FM-1: nearly everything runs in a
simulator.

## Set up

You need git, a C compiler, and Python 3.11 or later with Pillow. For the browser version and the website, also Zig and fm1-reader, which the first
command below fetches and checks, and Node 22 and Chrome for the tests of the Play page. Without Chrome, the one that presses its buttons says it was skipped.

```
git clone --recursive https://github.com/nicholas-mercer/zoomies
cd zoomies
python3 -m pip install pillow
base/tools/setup_toolchain.sh --only zig,fm1-reader
```

Forgot `--recursive`? `git submodule update --init --recursive`.

## Build and test

| Command | What you get |
| --- | --- |
| `./tests/run_tests.sh` | Every test of the instrument, in the simulator. A few minutes. **Run this before you send anything** |
| `./tests/run_site.sh` | Builds the browser version and the website, then tests sharing, the Play page and every link |
| `./build.sh --host` | The simulator, `app/build/host/zoomies_host` |
| `./build.sh --web` | The browser version, `app/build/emu` |
| `python3 tools/get_release.py && python3 site/build.py` | The website with the browser version in it, `app/build/site` |
| `python3 tools/lab/lab.py quick` | The sound, measured: clicks, gates, tuning, timing. Ten seconds |
| `./tools/workbench.sh` | [The Workbench](docs/workbench/README.md): the simulator, an FM-1 or a demo in one terminal window |

To look at the website: `python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site`, then <http://127.0.0.1:8480/>.

The real FM-1 package (`./build.sh`) needs the chip maker's compiler, which only runs on x86-64 Linux. You don't need it: GitHub builds one for every pull request that touches the instrument. [Testing and measuring](docs/TESTING.md) has that, the listening pages, how to compare two builds sample for sample, and how to read an FM-1's own counters.

## Find your way around

| Where | What |
| --- | --- |
| `app/music/` | The tune, the song, what the cats do to it, catching. Whole numbers only, and it knows nothing about sound or the screen |
| `app/sound/` | The voice, the bass, the effects |
| `app/play.h` | The music playing the sound, MIDI, and clocks |
| `app/save/` | Creations as bytes, in flash and in files |
| `app/pets/` | How well the household knows you, and how they feel |
| `app/ui/` | The room, the pages, the sprites, and everything a cat says (`help.h`) |
| `app/app.c` | Buttons and knobs, pages, boxes, undo, files over USB |
| `app/vibes.h`, `app/music/worlds.h` | The places (vibes): sound, colours, which eight are on the shelf, and what kinds of tune each allows |
| `app/web.c` | The one thing only the website asks: what is in this file? |
| `app/tests/`, `tests/` | Simulator scripts, and the rest |
| `site/` | The website |
| `site/js/` | The Play page: sharing (`play.js`, `carry.js`), Big controls (`easy*.js`, `bridge.js`), recipes (`recipe.js`), recording (`keep*.js`) |
| `tools/workbench/` | The Workbench. [How it is put together](docs/workbench/ARCHITECTURE.md) |
| `tools/lab/`, `tools/listen/` | Measuring the sound, and pages of clips to listen to |
| `base/` | fm1-base, which does the hardware. A pinned submodule: please don't change it here |

[ARCHITECTURE.md](docs/ARCHITECTURE.md) follows one key press through all of it. What has to stay true, for saves, sound, music, places, PAWS ON, recipes and the browser, is in [docs/contracts](docs/contracts). [AGENTS.md](AGENTS.md) is the short list of rules for anyone, person or program, changing the code.

## Good first changes

- **A cat explains something badly.** The words are in `app/ui/help.h`. A test checks that they fit the screen.
- **A sprite could be better.** They are drawn in letters, in `app/ui/sprites.h`, and the website uses the same ones.
- **A page or a doc is unclear.** `docs/MANUAL.md`, `docs/INSTALL.md` and `docs/SUPPORT.md` are also pages of the website.
- **Something isn't tested.** Copy a script from `app/tests/`. They read like instructions: press this, wait, expect that.

Bigger things, such as a new vibe, a new control or a different save format, are worth an issue first, so you don't build something we can't take.

## What we hold on to

- **Never a wrong note, and nothing lost without a warning.** Big changes (a new tune, a new place, a box or a file opened, a box packed over) can be taken back by holding HOME, one step. Knob turns can't: turn it back. Anything about to be replaced says so first.
- **Creations keep opening.** Everything saved since 1.4.0-beta1 opens, and a change to the format or to how a kept tune plays needs a new version that still reads the old one. (Boxes from 1.3.0-beta1 and older were let go, once, and that is not to happen again.) A creation keeps its knob positions, not its audio, so changing a sound changes old creations too: that's a decision, never a side effect. [The contract](docs/contracts/saves.md).
- **No waiting in the audio interrupt.** [ARCHITECTURE.md](docs/ARCHITECTURE.md) has the rules.
- **Plain words first.** Say what it does, then be funny if there's room.
- **Say what you know.** A simulator isn't an FM-1. Say which one you tried, once, where it matters. Known limits live in [SUPPORT.md](docs/SUPPORT.md), not on every page.

## Send it

1. Make a branch, with one thing on it.
2. Run `./tests/run_tests.sh`, and `./tests/run_site.sh` if you touched the site or sharing.
3. Open a pull request. Say what changes for a player, how you checked, and whether you tried it on an FM-1. A picture helps if the screen changed.

Contributions are under GPL-3.0-only, like the rest. Please don't put in sounds, pictures or code you don't have the right to share.
