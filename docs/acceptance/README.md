# Is it right to play?

**Version 1,** 31 December 2026. One list for every round, so results from two builds can be held against each other. **No result has been written down yet.** The owner reported "working on device" on 31 December 2026, without details. Change a step, and it's version 2: here and in [the guide](../../tools/workbench/guides/play-acceptance.toml).

## Ten minutes on your FM-1

It works with what is on it now. No test build is needed. Nothing in it writes over a full box or changes the firmware.

1. Copy your boxes: `./tools/session.sh backup --to ~/Desktop/boxes`. Have one **empty** box.
2. `./tools/workbench.sh`, choose your FM-1, then `2`. Pick **Playing it, version 1**, give it a name such as `play-1`, and start. It shows one step at a time and writes down when each began and ended. It presses nothing for you.
3. At each step, `n` and a few words. "Fine" is a result too. A step you can't do: skip it, and that is written down as well.
4. Stop, then pack it up:

```bash
./tools/session.sh bundle last --to ~/Desktop/play-1.zip
```

**Give an agent that zip,** and say: *"The result of docs/acceptance, version 1. Compare it with the automated part, and fix only what you can make happen again."* The zip has the exact version, how long each step took, the load, late blocks, your marks and your notes. No tunes are in it.

Without the Workbench: the steps are readable in [the guide](../../tools/workbench/guides/play-acceptance.toml). Write down the version the Play page shows, and what you saw.

**With somebody new:** [ten minutes, eight things to ask](../understandable-play/CONSOLIDATION.md#ten-minutes-with-somebody-new). That is the only way to find out whether it's understood.

## What is checked without hands

| | By itself | Together |
| --- | --- | --- |
| HOME: says it first, never mind, out, back, older handfuls, a big change | `app/tests/recovery.txt` | `tests/accept_test.py`: a time that runs out during the hold, a note that fades during it, a tune sent during it |
| Yarn and notes that stay, a learned tune, Start from other gear | `yours.txt`, `handfuls.txt`, `learned.txt`, `recovery.txt` | a learned tune, PAWS ON over it, then HOME back to before it |
| PAWS ON: held or open, two in a group, four at once, a knob meanwhile, every way out | `app/tests/paws.txt` | |
| PULSE and SWELL: FX there and back, with a key held too, every way out | `app/tests/intime.txt` | `tests/timed_test.py`: on the bar and the beat, clocks from outside, a file and a box meanwhile |
| Saved or shared with paws on | a box packed on the panel: `paws.txt` | the file read over USB is the same to the byte, a box packed over USB, and a tune sent, with all four down |
| The window loses focus | | `tests/play_test.mjs`: the key is let go of |
| What it costs | `lean_test cost`, on a computer. **Not an FM-1's load** | |

They ask the tune, the air, the knobs and the boxes. What the screen says is only checked where it is a promise.

```bash
python3 tests/accept_test.py
```

**What only hands can tell:** whether it can be read, whether the keys on the screen are the keys under your fingers, whether a quarter of a second is a good length for a tap, clicks, real load, and whether a box is there after switching off.

## Found while making this, and mended

**HOME could say one thing and do another.** It says what it will do from a quarter of a second on, and does it at 0.55 s. In between, that could change:

| What happened, on 1.7.1-beta1 | Then |
| --- | --- |
| Notes taken out, HOME held again after about 9.5 seconds: "puts your notes back in". The ten seconds ran out | It went back to before the new tune |
| "removes your 1 note", and that note faded by itself | The same |
| "removes your 1 note", and a computer sent a tune | That tune was undone |

Now it does what it said, or nothing: NOTHING DONE, "it changed meanwhile. Hold HOME again". What goes first, and how long a hold is, are as they were. The old tune could be had back by holding HOME again, so nothing was lost for good.
