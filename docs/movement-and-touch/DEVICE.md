# On an FM-1: 1.9.0-beta1

About 30 minutes. **Nobody has done this yet.** What it settles: whether an FM-1 keeps up with the new WIGGLE and TOUCH, and whether they're as nice there as on a computer.

Stop if it restarts by itself, a note hangs for good, or the sound breaks up. **To start any FM-1 in recovery: REC.** Never OCT− and OCT+, that is the panel's setup.

## Before

1. In this repository's folder, back up every box, and read what it says at the end. If it says NOT A COMPLETE BACKUP, stop.

   ```bash
   ./tools/session.sh backup --to ~/Desktop/boxes-before
   ```

2. Make three creations and pack them. **A:** SUNBEAM, SOFT 80. **B:** BIG ROOM, BRIGHT 85, AMOUNT 60, WHERE at brightness. **C:** RUST CLAWS, all four knobs right, LENGTH, TAIL, WIDE, GROWL, GRIT, SWIRL, ECHO and ROOMY high.
3. Install 1.9.0-beta1 [from the website](https://ifitfitsitsits.cc/install/). Open the Workbench and read the version on the Overview: `1.9.0-beta1`. Do the listening once with it closed.

   ```bash
   ./tools/workbench.sh
   ```

## Ten minutes, if that's all there is

Numbers 1, 5, 6 and 7. If those are fine, the rest can wait.

## All of it

| | Do | Listen for |
| --- | --- | --- |
| 1 | BIG ROOM, 3 AM and RAINY WINDOW as they come, a minute each | Is it still that place? RAINY WINDOW must be the same in both |
| 2 | Box B. A long note. LFO page: AMOUNT from nothing to full, slowly. Then WHERE, stop by stop | Where the knob begins to do something. A tick at each stop |
| 3 | Box A. Long notes, soft and hard. ENV page: SOFT from nothing to full | Does it come in, or does it only get later? |
| 4 | BIG ROOM: LENGTH from nothing to full. TOY BOX: BOUNCY to the right. RUST CLAWS: DREAMY to the left | Does it go on doing something to the end? |
| 5 | RUST CLAWS: one key as fast as you can, then three together, SNAP 80 | Clicks, missing notes |
| 6 | Box C, five minutes, ALGORITHM full | Breaking up, notes that go missing |
| 7 | Box C, PAWS ON: WOBBLE, SHINE, BLOOM and PUMP, one by one, then all four, turning BRIGHT meanwhile. FX, and PULSE and SWELL the same way | Let go: is it back where the knobs are, each time? |
| 8 | Change a knob, leave it alone for five minutes while it plays, then nap. Switch off and on. Open A, B and C again | The same knobs. The place where you left it |

Saving is as it was: five minutes apart at least while it plays, all at once when they nap, and a box the moment you pack it.

To hear the one before next to it, install [1.8.2-beta1's `.fwsc`](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.2-beta1) and open the same boxes: they fit both.

## How near the edge it is

Only if something breaks up, or for the numbers. The measuring packages time themselves, and aren't for playing. All of them call themselves `FM-1_636900`.

| | Package | From |
| --- | --- | --- |
| 1.9.0-beta1 | `zoomies-measuring.fwsc` | [Run 53047363190](https://github.com/nicholas-mercer/zoomies/actions/runs/53047363190), `zoomies-fm1-measuring-builds` |
| The sound before | `zoomies-measuring.fwsc` | [Run 53043837015](https://github.com/nicholas-mercer/zoomies/actions/runs/53043837015), SHA-256 `4f7df5375dfab50f507201f4de950d97aaef53c78923493d03b150a6b2673f2c` |

Box C for five minutes each, then 3 AM with everything up for three. Switch off and on before each, so that the counters start at nothing.

```bash
./tools/session.sh feel --package PACKAGE
```

Compare the longest block and the late blocks. A block has 5,805 µs. **A late block that the one before doesn't have, outside a save, means the new sound costs too much there.** Then one place can be made calmer, or either half taken back: [how](README.md#turning-it-down-or-back).

## What to write down

Version ______, date ______, memory chip ______

| | |
| --- | --- |
| Is each place still itself | |
| Ticks at WHERE | |
| Breaking up, missing notes: where, which knobs | |
| Back after PAWS ON | |
| Longest block, late blocks | |
| Boxes the same | |
