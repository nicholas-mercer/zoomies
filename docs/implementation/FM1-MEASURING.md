# Measuring an FM-1

**Nothing here has been run yet.** The tables are empty until somebody with an FM-1 fills them in. About 50 minutes, two installs.

What it settles: whether there's room for a sound effect (item 10 of [the stack](STACK.md)), what one core costs, and where the time goes. None of the
other candidates waits for it, but each has a short check of its own in STACK.md.

**For the living band** (its own branch): this evening, with [six things on top](LIVING-BAND.md#on-an-fm-1). Which files, backing up and going back: [the living band on an FM-1](DEVICE-AUDITION.md). Its recorder can take the readings for you.

## Which builds

From one "Test and build" run on GitHub, under Artifacts. **Write the commit down**: a result belongs to that commit and no other.

| Package | Artifact |
| --- | --- |
| `zoomies-measuring.fwsc`, both cores | `zoomies-fm1-measuring-builds` |
| `zoomies-measuring-one-core.fwsc` | the same |
| `zoomies.fwsc`, the ordinary build | `zoomies-fm1-test-build` |

They're test builds: unsigned, for your own FM-1, and not for playing. The measuring ones read a clock ten times in each 32 frames, which costs something, so step 5 checks how much.
All of them say `FM-1_636900`. **To start any FM-1 in recovery, REC.** Never OCT− and OCT+: that is the panel's setup.

Install with `python3 base/tools/fm1_install.py PACKAGE`, as [last time](../HARDWARE-TEST-TONIGHT.md). Saves stay. Save every box from the Play page first anyway.

## The evening

Same FM-1, cable and power throughout. Headphones on, at a level you know.

1. **Install the two-core measuring build.** Switch off and on, so the counters start at nothing.
2. **Each vibe for one minute, as it comes.** At the end of each, before you turn PRESETS: `python3 base/tools/fm1_companion.py params`, and keep what it prints.
   "This vibe" starts over when the vibe changes; "Longest block" is kept for each.
3. **The worst case: 5 minutes in RUST CLAWS, then 5 in LASER POINTER.** ALGORITHM full. TAIL, WIDE, GROWL, GRIT, SWIRL, ECHO and ROOMY high. Hold black keys 8 and 9, throw
   yarn all the time, REC every 8 bars or so. Then 3 in RAINY WINDOW with LENGTH, TAIL and WIDE full: held notes keep all six voices busy for longest. If you can: a clock coming in, and a computer taking the MIDI. `params` after each.
   **Then what is new: 3 minutes in UNDER THE SOFA** with FUZZY, BOUNCY, SQUELCH and GROWL full, then with all four knobs at 0; and 3 in BIG ROOM with DREAMY full, LENGTH and TAIL full, a drop every 16 bars.
   Listen once on the FM-1's own speaker or a small one: can you hear what G plays, or only that something hums?
4. During a drop: change the vibe, and pack a box. `params` once more. Write down what you heard.
5. **Install the ordinary build** and do step 3 for RUST CLAWS only. Compare "Highest load" and "Blocks too late" with step 3: the difference is what measuring costs.
6. **Install the one-core measuring build.** Steps 2 and 3, the new part of 3 too. Notes may go ("Times a note had to go"): that's what it's for.
7. Put back what you want to play.

Stop if it restarts by itself, or a note hangs for good. Write down the vibe, the minute and the counters if it still answers.

## What to write down

Commit: ______  Package SHA-256: ______  Memory chip: ______  Date: ______

| Vibe | Highest load | Longest block, µs | Late blocks | This core's voices | Chords, bass | Second core's | Effects | Music, MIDI |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM, SMALL CAT | | | | | | | | |
| BLACK FUR | | | | | | | | |
| RUST CLAWS | | | | | | | | |
| SUNBEAM | | | | | | | | |
| 3 AM | | | | | | | | |
| UNDER THE SOFA | | | | | | | | |
| RAINY WINDOW | | | | | | | | |
| LASER POINTER | | | | | | | | |
| Worst case, RUST CLAWS | | | | | | | | |
| Worst case, LASER POINTER | | | | | | | | |
| G's voice, UNDER THE SOFA | | | | | | | | |
| Long tails, BIG ROOM | | | | | | | | |

And once: main stack left ____, interrupt stack left ____, second core's ____ (−1: not measured), requests missed ____. The same table again for one core.

A block has 5,805 µs. Stages are the longest **block's** share, each from its own worst block, so a row adds up to more than its longest block.
"Second core's" is the time this core waited for it, or, on one core, did its voices.

## What would pass

Guesses until there are numbers: at most 80% on two cores in step 3, no late block outside a save, no note dropped on two cores, no fault on one core and at least 3 notes at once, a
quarter of each stack free. If the first real numbers say these are the wrong lines, move the lines and say so.
