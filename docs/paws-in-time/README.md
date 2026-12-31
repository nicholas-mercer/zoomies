# PAWS ON in time

**An experiment, 31 December 2026, from `main` at `e5f0f14` (1.7.2-beta1). It isn't in Zoomies.** `app/` has not changed by a letter. Nobody has listened to it yet, and no FM-1 has run it.

## Listen first

```bash
python3 tools/timed/listen.py && open app/build/timed/listen/index.html
```

Ten pairs, about ten minutes. In each, the same tune and the same hands, and only the gesture differs: the one there is, or one that knows where the beat is. The page doesn't say which. It asks which one sounds meant, which answers the hand soon enough, and which you'd rather have. Copy your answers, then open `key.html`.

Both of a pair are brought to the same loudness, with one gain for the whole clip. "Untouched" is as it came. The gains and the exact command for each clip are in `key.html`. Seeds are 15001 to 15010, in order: none was picked.

| Pairs | What is compared | Where |
| --- | --- | --- |
| 1 to 4 | WOBBLE or PULSE: on a beat, between beats in a busy place, long quiet notes, a tempo that drops meanwhile | BIG ROOM, RUST CLAWS, RAINY WINDOW, LASER POINTER |
| 5 to 7 | SHINE or SWELL: at the start of a bar, between beats in a busy place, late in a bar | BIG ROOM, RUST CLAWS, BLACK FUR |
| 8 | SHINE and BLOOM together, or SWELL. Is it the timing, or only that there's more of it? | 3 AM |
| 9 | Let go early, twice | BIG ROOM |
| 10 | Played for 40 seconds | 3 AM |

## The two

![Where each one puts the filter](shape.svg)

**PULSE**, against WOBBLE. The filter is brightest on every beat and darkest between them. Slower than 89 BPM it opens twice a beat, so that it stays near WOBBLE's two a second. WOBBLE runs by itself at about two a second, wherever the beat is. WOBBLE also speeds up the place's own LFO. PULSE leaves that alone, so that is a second difference between them.

**SWELL**, against SHINE. The filter opens a little at once, then further until a bar line, while echo and room grow. On the bar line the echo and room drop away in about 60 ms, and it stays open for as long as you hold it. SHINE is open after a fifth of a second.

**No echo throw, because it wouldn't be one.** All the sound goes into the echo all the time, and ECHO turns up what comes out of it and how much goes round again. So turning it up for a moment uncovers echoes of everything from before, and turning it down cuts them off. A real throw sends one note in and lets it ring. That needs another way into the echo, which is a new effect. PUMP isn't here either: it ducks on the beat already.

## What they promise

| When | What happens |
| --- | --- |
| Press | It begins at once, always. Nothing is armed and nothing waits. SWELL has gone more than an eighth of its way after 0.12 s; PULSE more than 80% after a quarter of a second |
| Which bar line | The next one, or the one after if that is less than a beat away. So SWELL takes one beat to five |
| Let go, before the bar or after | Home from wherever it is, as smoothly as WOBBLE and SHINE go. The bar line that was meant does nothing |
| Press again before it's home | It starts from there, without a step, and aims at a new bar line |
| Another key of the same four | Further, or less far. Not a new press |
| Several at once | Each by itself, with BLOOM and PUMP too |
| The tempo changes, or a clock takes over, wobbles or is lost | It arrives where the music's bar line is by then. PULSE stays on the beat, once or twice as it was when pressed |
| Start from other gear, in the middle | The music goes back to its first bar, so the bar line that was meant isn't coming. Both go home, and wait for a new press |
| Stop, or PLAY | Home. Continue or PLAY again doesn't bring it back |
| Pressed while nothing plays | Nothing, then or later. There is no beat to be in time with. **WOBBLE and SHINE do work then** |
| HOME, black key 11, another vibe, undo, a box, a tune from a computer, the window losing focus | The key counts as let go of, by the same code as for the four there are |
| A knob meanwhile | That is a knob, and it's what you come back to |
| Saves, links, MIDI, undo, what he learns | Nothing of it is in any of them |

A bar is 16 steps, and a beat 4, counted by the music itself (`mus.now` in `app/play.h`), not by a clock on the wall. It is looked at every 32 frames, 0.7 ms.

**A clock from outside has no bars in it.** Only Start says where one begins. Join a drum machine that is already running, and SWELL arrives on Zoomies' bar line, which may be the machine's second beat.

**The screen says nothing about when.** In the experimental build the names are PULSE and SWELL, and that's all. In the listening page the times of each press are written beside it.

## How it is made

[timed.h](../../tools/timed/timed.h) is all of it: 80 bytes, no buffer, worked out where the four gestures are. It moves the same settings, and never past where the four can already put them. [build.py](../../tools/timed/build.py) copies `app/`, puts it in, and stops if a line it changes isn't there exactly once. In that copy PULSE is on WOBBLE's keys and SWELL on SHINE's. That is only so there is something to press. It isn't a proposal: which key, if any, is for later.

## Checked, on a computer

```bash
python3 tests/timed_test.py
```

| | |
| --- | --- |
| On the bar | 328 presses, 40 to 220 BPM: SWELL arrives in the same 32 frames in which the music strikes its bar |
| On the beat | PULSE is brightest within 9 ms of it, 60 to 220 BPM. Most of that is on purpose: it is smoothed by 7 ms, so that a beat that moves is no click |
| Cancelled | Let go at some 40 places around a bar line: it never goes on by a hair, and it is home. A press of 0.7 ms too |
| Clocks | 12 presses with 4 ms of jitter, half with the clock lost on the way; one taking over; Start, Stop, Continue |
| Every place | One, the other, both, and all four together: loudest peak 0.81, at most 0.4 dB louder than without, no steps, and afterwards the very numbers the knobs alone give |
| The panel | Every way out in the table above, but the window's focus. That is tested for the released gestures (`tests/play_test.mjs`), and is a key let go of |
| Files | Read over USB with both held: the same to the byte |
| The released instrument | The copy with nothing in time, or nothing held, or only BLOOM and PUMP: the same in every sample and MIDI message, nine places, 40 s each |

Break the experiment on purpose, and these notice: Start ignored, Stop ignored, a tick late, off the beat, going on after it was let go of.

**Load, on this Mac:** RUST CLAWS takes 53 µs a block and 73 at the 99th percentile, with or without either, and with all four held. The clock there counts whole microseconds. **That is not an FM-1's load.**

## Five minutes on an FM-1

Only if you liked one by ear. GitHub builds two packages with every push: `zoomies-fm1-in-time-experiment`, under "Test and build". `zoomies-in-time-test-measuring.fwsc` is the one for this. It calls itself a test build, says `build = in-time-measuring`, and its PAWS ON page says PULSE and SWELL. Put it on as you did the last measuring build. To go back, install 1.7.2-beta1 again from [the website](https://ifitfitsitsits.cc/install/). Boxes and settings have the same format in both.

First `./tools/session.sh backup --to ~/Desktop/boxes`. Then switch off and on, and:

```bash
./tools/session.sh in-time --package PATH/TO/zoomies-in-time-test-measuring.fwsc
```

| When | Do | Type, then Enter |
| --- | --- | --- |
| 0:00 | PRESETS to **RUST CLAWS**. A minute, no paws | `w` |
| 1:00 | FX twice. Hold white 4 for four bars. Then white 8, pressed anywhere in a bar, until a bar after it arrives. Eight times | `m` |
| 2:30 | White 4, 8, 12 and 16 together, a minute | `m` |
| 3:30 | White 8, let go just before the bar. Five times. Does anything come after? | `m` |
| 4:00 | A drum machine's clock into the MIDI jack, if there is one: Start, white 4, change its tempo, Stop | `m` |

Then the summary: RUST CLAWS' highest load and longest block against the first minute, late blocks, notes that had to go. It was 78 to 80% before PAWS ON existed. Over 88% notes go. And by ear: is the arrival on the beat you hear, through the FM-1's own delay?

## Before it could go in

1. **The owner's answers to the page.** If neither wins, neither goes in.
2. **The ten minutes in [acceptance](../acceptance/README.md).** There is still no written result, so it isn't known whether the four there are are understood. This doesn't count as that.
3. The five minutes above, on an FM-1.
4. A decision about keys: in the place of one there is, or not at all. A fifth group isn't on offer.
5. What a press should do while nothing plays, and whether the screen should show the bar coming.
