# Comparing them on an FM-1

For the owner's own FM-1, later. About 40 minutes, three installs. **Nobody has done this yet, and neither experiment has run on an FM-1.** Do [the listening page](README.md#listen-first) first: it may leave only one to try.

Stop if it restarts by itself, a note hangs for good, or the sound breaks up. **To start any FM-1 in recovery: REC.** Never OCT− and OCT+, that is the panel's setup.

## Which package is which

All from one "Test and build" run. The pull request has the run and the checksums.

| | Package | What it says when asked |
| --- | --- | --- |
| Ordinary | `zoomies.fwsc`, in `zoomies-fm1-test-build` | Version `DEV`, no `feel` |
| gentle | `zoomies-trial-gentle.fwsc`, in `zoomies-fm1-TRIALS-not-a-release` | Version `TRIAL gentle`, `feel=gentle` |
| lively | `zoomies-trial-lively.fwsc`, in the same | Version `TRIAL lively`, `feel=lively` |

The two `-measuring` ones time themselves. They're for the last part, not for playing. All of them call themselves `FM-1_636900`: go by the version.

## Before

1. In this branch's folder, back up every box, and read what it says at the end. If it says NOT A COMPLETE BACKUP, stop.

   ```bash
   ./tools/session.sh backup --to ~/Desktop/boxes-before
   ```

2. On the ordinary one, make three creations and pack them. **A:** SUNBEAM, SOFT 80. **B:** BIG ROOM, BRIGHT 85, AMOUNT 60, WHERE at brightness. **C:** RUST CLAWS, all four knobs right, LENGTH, TAIL, WIDE, GROWL, GRIT, SWIRL, ECHO and ROOMY high.

## For each of the three: ordinary, gentle, lively

Install, with the package's own path:

```bash
~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_install.py PACKAGE
```

Open the Workbench and read the version on the Overview. Is it the one you mean? Keep it open if you like, but do the listening once with it closed.

```bash
./tools/workbench.sh
```

| | Do | Listen for |
| --- | --- | --- |
| 1 | BIG ROOM, 3 AM and RAINY WINDOW as they come, a minute each | Is it still that place? RAINY WINDOW must be the same in all three |
| 2 | Box B. A long note. LFO page: AMOUNT from nothing to full, slowly. Then WHERE, stop by stop | Where the knob begins to do something. A tick at each stop |
| 3 | Box A. Long notes, soft and hard. ENV page: SOFT from nothing to full | Does it come in, or does it only get later? |
| 4 | BIG ROOM: LENGTH from nothing to full. TOY BOX: BOUNCY to the right. RUST CLAWS: DREAMY to the left | Does it go on doing something to the end? |
| 5 | RUST CLAWS: one key as fast as you can, then three together, SNAP 80 | Clicks, missing notes |
| 6 | Box C, five minutes, ALGORITHM full | Breaking up, notes that go missing |
| 7 | Box C, PAWS ON: WOBBLE, SHINE, BLOOM and PUMP, one by one, then all four, turning BRIGHT meanwhile. FX, and PULSE and SWELL the same way | Let go: is it back where the knobs are, each time? |
| 8 | Change a knob, leave it alone for five minutes while it plays, then nap. Switch off and on. Open A, B and C again | The same knobs. The place where you left it |

Saving is as it was: five minutes apart at least while it plays, all at once when they nap, and a box the moment you pack it.

## How near the edge it is

Once with the ordinary measuring package (`zoomies-fm1-measuring-builds`), once with the trial's. Box C for five minutes each, then 3 AM with everything up for three. Switch off and on before each, so that the counters start at nothing.

```bash
./tools/session.sh feel-gentle --package PACKAGE
```

Compare the longest block and the late blocks. A block has 5,805 µs. **Any late block that the ordinary one doesn't have, outside a save, is a no** until somebody has looked at it.

## After

Install the release from the website again, or keep the one you like. Back up once more and compare: only the boxes you packed, what's playing, and the lists of them may differ.

## What to write down

Commit ______, date ______, memory chip ______

| | Ordinary | gentle | lively |
| --- | --- | --- | --- |
| Rather: movement / touch | | | |
| Ticks at WHERE | | | |
| Is each place still itself | | | |
| Longest block, late blocks | | | |
| Back after PAWS ON | | | |
| Boxes the same | | | |
