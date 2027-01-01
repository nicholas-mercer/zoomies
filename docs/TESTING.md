# Testing and measuring

What to run, what each thing can and can't tell you, and how to look at a real FM-1 without guessing. Nearly everything runs in a simulator: the FM-1's own C, built for your computer.

**A simulator isn't an FM-1.** It knows the notes, the screen, the saves and the MIDI messages exactly. It knows nothing about an FM-1's load, converters, speaker, flash timing or how a key feels. Say which one a result came from.

## What to run

| Command | What it tells you | Needs |
| --- | --- | --- |
| `./tests/run_tests.sh` | Every test of the instrument: the music's rules, the sound's limits, saves, MIDI, and the whole app pressed by scripts in the simulator (`app/tests/*.txt`). A few minutes. **Before you send anything** | A C compiler, Python 3.11, Pillow |
| `./tests/run_site.sh` | Builds the browser version and the website, then tests sharing, the Play page in Chrome, recording, and every link | Zig and fm1-reader (`base/tools/setup_toolchain.sh --only zig,fm1-reader`), Node 22, Chrome |
| `python3 tools/lab/lab.py quick` | The sound, measured: clicks, gates left open, tuning, timing, in every place. Ten seconds. CI runs it | `pip install -r tools/lab/requirements.txt` |
| `python3 tools/lab/lab.py full` | That, with all 28 sound knobs at three positions in all nine places. A minute and a half | the same |
| `python3 tools/lab/steady.py v1.13.0-beta1 now` | Are two builds the same instrument, sample for sample and message for message? Use it to show a change didn't touch the sound, or exactly which places it did | git, a C compiler |
| `sh tools/audition.sh` | Pages to listen to: each place on one loudspeaker, and the shelf's sounds before and after | ffmpeg, numpy, scipy |
| `./tools/workbench.sh` | [The Workbench](workbench/README.md): the simulator, an FM-1, or a demo, in one terminal window | `tools/workbench/requirements.txt` |
| `python3 tools/what_changed.py --test` | That CI's own rule for which jobs a change needs still holds | |

A simulator script reads like instructions: press this, wait, expect that. To test something new, copy the nearest one in `app/tests/`.

### What the lab's answers mean

- **Wrong:** a sum that isn't a number, full scale reached, a gate open after a stop, sound that goes on after it, six seconds of nothing while it plays, a beat over 1 ms off, a note out of tune or never let go, the same render twice and not the same. These fail.
- **To look at:** a corner in the wave where there's no reason for one, a render that moved since the kept one. These don't fail.
- **Only described:** level, brightness, width. Loud, dark, empty and rough can all be right.

It can't say whether something is good. Every measure is first tried on a signal made for it and on one that only looks like it, on every run.

On one computer with one compiler, two renders are the same to the last bit. With another compiler, sums round differently, and it compares notes and levels to 0.5 dB. The notes themselves are whole numbers and the same everywhere. The simulator's voice guard follows how busy the computer is, so `steady.py` holds the load still.

## Building for an FM-1

| Command | What you get |
| --- | --- |
| `./build.sh --host` | The simulator, `app/build/host/zoomies_host` |
| `./build.sh --web` | The browser version, `app/build/emu` |
| `python3 tools/get_release.py && python3 site/build.py` | The website with the browser version in it, `app/build/site` |
| `./build.sh --rfm1` | A package for the RemoteFM1 app. **Not** for an FM-1 |
| `./build.sh` | The real FM-1 package, `app/build/zoomies.fwsc` |
| `python3 tools/measuring_build.py` | An FM-1 package with extra counters: where the time goes, and when a block was late |

The last two need the chip maker's compiler, which only runs on x86-64 Linux. On a Mac it runs through Docker or podman after `base/tools/setup_toolchain.sh --only jieli,ac79-sdk`. Or let GitHub do it: every pull request that touches the instrument builds all of them, under "Test and build" → Artifacts. Those are test builds. They all say `FM-1_636900`, they aren't signed, and they are for your own FM-1.

**Recovery on any FM-1 is REC held while switching on.** Never OCT− and OCT+: in Zoomies that is the panel's calibration. [Installing](INSTALL.md) has the rest.

## Does an FM-1 keep up?

The FM-1 counts for itself, and `./tools/session.sh NAME` (or the Workbench) writes its counters and your notes down every five seconds while you play. It only reads: no note, no knob, no save. Type `c` and Enter the moment you hear a click. `./tools/session.sh bundle last --to FILE.zip` makes a small zip of a session to show somebody; no tunes are in it, and it is sent nowhere.

Close the Play page and any DAW first: an FM-1 answers one program at a time.

### What the numbers mean

The FM-1 works out sound 256 frames at a time, 44,100 a second, so a block has **5,805 µs**. The first core does two of the six voices and everything else; the second does the other four, and the first waits for it.

| What it says | What it is | Beware |
| --- | --- | --- |
| Load now | The first core's whole block, waiting included, as a share of 5,805 µs, smoothed over about 0.1 s | One slow block hardly shows |
| Highest load, for each place | The highest that smoothed number has been since switching on | Without the place's first second |
| Blocks too late, for each place | Blocks still being worked out when they should have been playing | Counts one, however many were lost. Without the first second |
| Times a note had to go | The guard: over 88% it plays a note fewer, down to three; under 65% it gives one back | Above 0 means it was tight, even with nothing late |
| Cores | 2, or 1 and why | A second core that fails once stays off until the FM-1 is switched off |

A measuring build adds: each stage's longest and average time for the current place; the longest unsmoothed block for each place (over 5,805 is late); and late and left-out blocks sorted by *when*: the first second, a new place's first second, a save, or any other time. That last number is the one to watch. It says when, not why.

**Counters are kept for each place and only go up until the FM-1 is switched off.** So for a number you can trust: one tune, one place, PLAY to nap, ten seconds, off and on, then play and read once.

### What would be good enough

| | Good | Look into it | Not good |
| --- | --- | --- | --- |
| Longest block, outside saves | Under 5,805 µs | Over 5,200 | Over 5,805 |
| Late blocks, not at a save | 0 | 1, once | Again in a second session |
| Highest load, as a place comes | Under 80% | 80 to 88 | Over 88: notes go |
| Cores | 2 throughout | | 1 |
| Restarts, hanging notes | 0 | | Any |

### What has been measured

On one FM-1 (memory chip 856014), with a measuring build of 1.6.0-beta1's sound, over about five minutes in three places:

- **Saves make blocks late, and nothing else did.** Each save left out two or three blocks (12 to 17 ms) while interrupts were off for the flash erase. Outside saves: none late, none left out. This is the short dip you hear at a save, and why saves are kept five minutes apart while playing.
- Highest load: 3 AM 59%, RUST CLAWS 78%, BIG ROOM 59%. No note had to go, both cores throughout. A computer's order of which place is dearest does not carry over to an FM-1.
- fm1-base can erase in slices with interrupts let in between (`FM1B_ERASE_SLICED`, `tools/measuring_build.py --sliced`), which should keep the sound on through a save. It has never run on an FM-1 and it touches the part that keeps people's tunes, so no release uses it.

Not measured: the other six places, every knob full, an hour, a clock and MIDI from outside, one core, and the newer memory chip (B36014).

## Ten minutes with your hands

Tests can't tell whether a screen can be read at arm's length, whether a quarter of a second is a good length for a tap, or whether a box is there after switching off. For that there's one list, the same every time, so two builds can be compared: `./tools/workbench.sh`, choose your FM-1, then `2` and **Playing it**. It shows one step at a time and writes down when each began and ended. The steps are readable in `tools/workbench/guides/play-acceptance.toml`; change one, and bump its version. Copy your boxes first (`./tools/session.sh backup --to DIR`) and have one empty box. `tests/accept_test.py` is the part of the same list that needs no hands.

## Ten minutes with somebody new

The only way to find out whether it's understood. One person who hasn't used Zoomies, on an FM-1 or the Play page. Say only: *"This plays by itself. White keys add to it. Do what I ask, and say what you're thinking."* Don't point. If they're stuck for a minute, say "the screen may help", and write that down.

| Ask | What should happen |
| --- | --- |
| "Add a few notes of your own. Which ones are yours?" | White keys. They point at the rings |
| "Will those stay?" | They say no, from the screen |
| "Take them out again." | They hold HOME past the line |
| "Make it so they're asleep when you switch it on." | SEL three times, KNOB 3 |
| "Hold the last black key. Bend the sound, then make it normal again." | White keys, let go |
| "Get out of here." | They let go of black key 11 |
| "Now do that with one hand, and get out." | FX, FX. HOME |
| "Keep this one." | SAVE, a white key |

Afterwards: "What does the ring mean?" "What does HOME do?" Write down their words, not better ones, and how long each took. Three people are enough to see where it goes wrong, and too few to say that it doesn't. An issue with what you saw is the most useful thing anybody can send.
