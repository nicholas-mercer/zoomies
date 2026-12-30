# What Zoomies is today

Read from commit `72fdbaf` on `main` (the tag `v1.1.0-beta1` is `c943a4f`; nothing under `app/` has changed since) on 29 December 2026.

How to read the labels:

| Label | Means |
| --- | --- |
| **Source** | Read in the code at this commit |
| **Host** | Run on a computer today. Says nothing about FM-1 speed |
| **FM-1** | Seen on a real FM-1: one unit, with the older memory chip (856014), as recorded in this repository |
| **Documented** | A document says so and the code was not checked, or cannot show it |
| **Unknown** | Nobody has measured it |

## 1. How the music is made

Everything here is integer arithmetic in [music.c](../../app/music/music.c). It makes no sound; it lists events, and [play.h](../../app/play.h) sends them to the synth and to MIDI.

| Part | What it does now (Source) | Where |
| --- | --- | --- |
| Tune | One 32-step hook, two bars, knitted from a seed. Bar 2 opens like bar 1 and ends on "home" (degree 5) | `knit()`, line 146 |
| Rhythm | 6 written one-bar patterns for each of 4 feels, one chosen for each bar | `RHYTHM`, line 9 |
| Notes | 5 five-note moods. A note on the beat steps down if it clashes with the bass by a semitone or tritone | `music_degree()`, line 118 |
| Harmony | 4 fixed chords for each mood, 2 bars each, so the same 8 bars for ever | `ROOTS`, line 5 |
| Bass (G) | 4 patterns, always on the root. An octave up after a drop, or once in 8 bars when he's happy | `bass()`, line 268 |
| Chords (Mr. Pickles) | Root plus the two best-fitting notes of the mood. Not led smoothly from the last chord | `chord()`, line 255 |
| Sparkles (Zed) | High, off the beat, from a hash of the seed. They appear as ZOOMIES rises | `knit()`, `pick()` |
| Change | Every half bar, by chance: the boys knock a note, or Zed puts one back | `swat()`, line 340 |
| Song | 7 parts, 44 bars, then back to the **second** part. Parts change who rests and how lively it is | `PART`, line 19 |
| Drop | One bar of build, a blink of silence, the slam, two bars of running | `new_bar()`, `build()` |
| Yarn | A white key sounds at once, bounces in time, and stays in the loop for a few rounds | `music_drop()`, line 229 |
| Moods of the pets | Nudge yarn's life, Zed's tidiness, G's turnaround and the drop's surge | `music_cheer()` |

At the vibes' own tempos (76 to 136 bpm) the 44 bars last from about 1:18 to 2:19.

### What that adds up to

I ran the unchanged music engine in a small throwaway harness to turn four impressions into numbers. **Host**, all seeds and vibes mixed as noted.

| Question | Result |
| --- | --- |
| How many different two-bar rhythms are there? | 36 for two of the feels, 30 for the other two (2,000 seeds each, at ZOOMIES 40) |
| Does the tune ever move on? | No. At ZOOMIES 40 with Zed up it is about 2 steps of 32 away from the first hook after 40 bars **and** after 640 |
| And with Zed in bed? | About 10 steps after 40 bars, then it levels off near 13 |
| Does "home" ever change by itself? | In 0 of 800 runs. Only catching, opening or a new tune sets it (`settle()`, line 351) |
| Does what you play change the tune? | In 0 of 200 runs. A four-note figure was gone after about 17 bars |
| How long does Pancake ever stop for? | The longest gap in 16 bars averages 6 sixteenths. The longest seen was 12, under one bar |
| Do notes on the beat belong to the chord? | 54% are its root, third or fifth |

So the engine drifts and returns, very reliably. It doesn't develop, and it doesn't use what you play. That is a design fact rather than a fault: it is why nothing ever falls apart.
The 54% is a description too. Colour notes are welcome; there is no target.

## 2. The sound

[sound.c](../../app/sound/sound.c). All **Source**.

- 6 lead voices: three detuned oscillators, FM, sub, noise, a wavefolder and a stereo 3-pole filter each. A mono bass. A three-note pad.
- One LFO with four destinations. Four macros in the room (BRIGHT, FUZZY, BOUNCY, DREAMY).
- Order: drive, pad, the hush, the drop, chorus, echo, room, PUMP, limiter. G's bass is dry and skips chorus, echo and room.
- Echo and room run at half rate. The echo buffer holds one second, is always being written even when ECHO is at nothing, and takes 88,200 bytes.
- No freeze, capture, reverse or granular effect exists. Apart from PUMP, the drop and DIVE, no effect knows what the music is doing.

## 3. Playing it

All **Source**, and it agrees with [the manual](../MANUAL.md).

Knobs: 9 pages of 4. ALGORITHM is ZOOMIES, PRESETS the vibe, SELECT the page. White keys are yarn, tap tempo or boxes. Black keys are who's in bed (1–4), song or loop (5), held effects (6–10) and the drop (11).

| Button | Tap | Hold |
| --- | --- | --- |
| PLAY | Up or nap | Starts asleep or awake |
| ARP | New tune | New sound |
| **SEQ** | Catch, let go | **free** |
| **REC** | The drop | **free** |
| HOME | Room, mischief | Undo, then a clean slate |
| SEL | Crew, household | Moods in or out |
| GLO | The band | Ask a cat |
| SAVE | Boxes | free |
| EDIT, ENV, LFO, FX | Pages | free |
| OCT−, OCT+ | Octave | free, **but never ask for them at power-on**: that is the panel's setup |

Three of these matter to the roadmap: SEQ and REC act on the way **down**, so a hold can only add to what the tap already did.

**Help and accessibility.** GLO held explains anything, from one table for the screen and the screen reader ([help.h](../../app/ui/help.h)). A card is four short lines and a simulator check makes sure they fit. There are 11 hints. The screen reader speaks through fm1-reader. Every new gesture needs a card, a spoken line and, if it's a control, a simulator script in `app/tests/`.

**MIDI.** Out over USB on four channels, with clock. Clock in from USB or the jack. **Notes that come in are ignored** (`app_render()`, [app.c](../../app/app.c) line 91). Velocity is not built in.

## 4. Keeping and undoing

- A **creation** is 184 bytes. The file adds a header and checksum: 196 bytes ([creation.h](../../app/save/creation.h)).
- 16 boxes in one flash object of 2,968 bytes; an object can be 3,840. With 16 boxes that leaves room for a creation of 238 bytes, so **54 bytes of growth**.
- Four spare bytes and four spare flag bits exist, but a reader **refuses** a file where they aren't zero. Using them needs a new `SAVE_VERSION` and a reader for both.
- [CONTRIBUTING](../../CONTRIBUTING.md) already says that changing what a seed sounds like needs a new save version.
- Undo is one step, in memory only, and doesn't cover knobs.
- Catch keeps the notes, who rests and the part of the song. Nothing can catch a moment that has already gone by.

What travels in a file, and what doesn't, is in [SHARING.md](SHARING.md#what-a-creation-is).

## 5. Performance

| Fact | Label |
| --- | --- |
| A block is 256 frames at 44.1 kHz: 5.8 ms, about 2.09 million cycles for each core at 360 MHz | Source, Documented |
| All music, MIDI and sound happens in the audio interrupt. The main loop asks through a 64-slot queue (`CMD_Q`); if it overflows, everything is sent again whole | Source |
| Sound is made 32 frames at a time. The second core does 4 of the 6 lead voices; the first does everything else | Source |
| The chip's own maths is on (`-DFM_COPEX`). A computer's result isn't bit-identical | Source |
| If the second core fails or is late, the first redoes its work and the second stays off until power-off | Source |
| Over 88% load a voice goes, down to 3. Below 65% for a while, one comes back ([load.h](../../app/load.h)) | Source |
| Both cores running, 51% to 75% load across the vibes, no voices dropped, four late blocks in all, half an hour of Rust Claws without a restart | FM-1, in [HARDWARE-TEST-TONIGHT.md](../HARDWARE-TEST-TONIGHT.md) lines 12–15 |
| The gap when it saves is much softer since `3dcc0c7` | FM-1, same place |
| Image 189,920 bytes. Memory pool 210,348 of 344,064 bytes used. RAM data 42,268 of 98,304 | Source: the release build's own report |
| One-core load, per-stage time, second-core time, stack margins | **Unknown** |
| A B36014 FM-1; an hour's run; the way home to M-VAVE's firmware | **Unknown** |

The load reading is a smoothed average, so it can hide one slow block. Late blocks are counted separately. `fm1_companion.py params` reads both, for each vibe.
The 75% is one unit's highest reading, **not** proof that 25% is free.

## 6. Three builds, one engine

| | FM-1 | Browser | FM-1 on one core |
| --- | --- | --- | --- |
| Music | Same C | Same C | Same C |
| Voices | 6 on two cores | 6, one after the other | 6, fewer under load |
| Maths | Chip's own | Ordinary float | Chip's own |
| Saves | Flash, with a dip | localStorage, silent | Flash, with a dip |
| Evidence | One unit | Tests, and the live site | Host test only |

## 7. Checks run for this research

- `./tests/run_tests.sh`: all passed, 35.9 s. Covers music, saves, pets, MIDI, sound in all 8 vibes, load shedding, 17 simulator scripts, sharing and help.
- The harness above, and a timing run of the browser build with no sound card, both from a scratch folder. Neither is in the repository.
- `./tests/run_site.sh` was **not** run. No FM-1 was touched and nothing was judged by ear.

## 8. Where documents and code disagree

| Document | Says | In fact |
| --- | --- | --- |
| [PLAN.md](../PLAN.md) line 7 | Has not been on an FM-1 yet | It has. Line 322 of the same file says so |
| PLAN.md line 322 | Budget: under 60% of **one** core on average, 80% at peak | The highest reading is 75% with **two** cores. The budget needs restating |
| PLAN.md line 351 | FEEL is a control | It is fixed by the vibe (line 38 explains the change) |
| PLAN.md line 260 | Drift | Not built, and says so |
| [V1.1-PASS.md](../V1.1-PASS.md), [V1-CANDIDATE.md](../V1-CANDIDATE.md) | Not pushed, not live | History. Both are live |
| [VERCEL-LAUNCH.md](../VERCEL-LAUNCH.md) | `site.toml` names no release | It names 1.1.0-beta1 |

I left all of these as they are.
