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
| `./tests/run_tests.sh` | Every test of the instrument, in the simulator. Under a minute. **Run this before you send anything** |
| `./tests/run_site.sh` | Builds the browser version and the website, then tests sharing and every link |
| `python3 tools/lab/lab.py quick` | The sound, measured: clicks, gates, tuning, timing. Ten seconds. [The lab](docs/design-by-playing/LAB.md) |
| `sh tools/listen/short.sh` | A page of short clips to listen to, from the code as it is. Needs ffmpeg |
| `sh tools/audition.sh` | Two pages to listen to: [what one loudspeaker loses](docs/trust-and-share/MONO.md) in each place, and the shelf's sounds before and after. A minute |
| `./build.sh --host` | The simulator, `app/build/host/zoomies_host` |
| `./build.sh --web` | The browser version, `app/build/emu` |
| `python3 site/build.py` | The website with the browser version in it, `app/build/site` |
| `./build.sh --rfm1` | A package for the RemoteFM1 app, `app/build/rfm1`. This is **not** for an FM-1 |
| `./build.sh` | The real FM-1 package, `app/build/zoomies.fwsc` |
| `./tools/session.sh NAME` | Writes down an FM-1's counters and your notes while you play it. It only reads. [How, and what the numbers mean](docs/performance/README.md) |
| `python3 tools/lab/steady.py v1.6.0-beta1 now` | Are two builds the same instrument, sample for sample? Under a minute |
| `./tools/workbench.sh` | [The Workbench](docs/workbench/README.md): all of this in one window of your terminal. An FM-1, the simulator, or a demo that needs neither. It also hands one pet's notes on to [another synth](docs/design-by-playing/EXTERNAL.md) |
| `./tools/session.sh bundle DIR --to FILE.zip` | Makes a small zip of a recorded session to show somebody. It needs no FM-1 and sends nothing. Without `--to` it only says what would be in it |
| `python3 tools/measuring_build.py` | An FM-1 package that times itself, for [an evening of measuring](docs/implementation/FM1-MEASURING.md), and says [when a block was late](docs/performance/README.md#what-the-numbers-mean) |

The last two need the chip maker's compiler, which only runs on x86-64 Linux. On a Mac it runs through Docker or podman, after
`base/tools/setup_toolchain.sh --only jieli,ac79-sdk`. Or let GitHub do it: every push builds one, under "Test and build".

To see how heavy the website is and how soon it shows: `node tools/measure_site.mjs` (Node 22 and Chrome; about a minute and a half). `--page /play/` measures one page.

To look at the website: `python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site`, then <http://127.0.0.1:8480/>.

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
| `app/vibes.h` | The vibes: sound, feel, colours, and which eight are on the shelf |
| `app/web.c` | The one thing only the website asks: what is in this file? |
| `app/tests/`, `tests/` | Simulator scripts, and the rest |
| `site/` | The website |
| `tools/workbench/` | The Workbench. [How it is put together](docs/workbench/ARCHITECTURE.md) |
| `base/` | fm1-base, which does the hardware. A pinned submodule: please don't change it here |

[ARCHITECTURE.md](docs/ARCHITECTURE.md) follows one key press through all of it.

## Good first changes

- **A cat explains something badly.** The words are in `app/ui/help.h`. A test checks that they fit the screen.
- **A sprite could be better.** They are drawn in letters, in `app/ui/sprites.h`, and the website uses the same ones.
- **A page or a doc is unclear.** `docs/MANUAL.md` and `docs/INSTALL.md` are also pages of the website.
- **Something isn't tested.** Copy a script from `app/tests/`. They read like instructions: press this, wait, expect that.

Bigger things, such as a new vibe, a new control or a different save format, are worth an issue first, so you don't build something we can't take.

## What we hold on to

- **Never a wrong note, never a lost creation.** Every surprise can be undone, and anything being replaced says so first.
- **Old saves still open.** What a seed sounds like is part of the save format too: change either, and `SAVE_VERSION` goes up and the old one is still read.
- **No waiting in the audio interrupt.** [ARCHITECTURE.md](docs/ARCHITECTURE.md) has the rules.
- **Plain words first.** Say what it does, then be funny if there's room.
- **Say what you know.** A simulator isn't an FM-1. If you haven't tried it on one, write that.

## Send it

1. Make a branch, with one thing on it.
2. Run `./tests/run_tests.sh`, and `./tests/run_site.sh` if you touched the site or sharing.
3. Open a pull request. Say what changes for a player, how you checked, and whether you tried it on an FM-1. A picture helps if the screen changed.

Contributions are under GPL-3.0-only, like the rest. Please don't put in sounds, pictures or code you don't have the right to share.
