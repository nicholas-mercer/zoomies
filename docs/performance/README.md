# Does it keep up?

How to find out what an FM-1 did, on which build, and how sure to be of it. One FM-1 has, on 30 December 2026: [what it said](#what-is-known). The 1.6.0-beta1 release itself has not been measured.

## The first session

About 12 minutes, with whatever Zoomies is on the FM-1 now. **Look first which that is:**

```bash
cd ~/Development/zoomies-performance-evidence && ~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_companion.py info
```

The 1.6.0-beta1 release says `FM-1_6369010600`. `DEV` and `FM-1_636900` is a test build, and then the session is about that one. The recorder writes down what it is, but doesn't stop you.

1. Close the website's Play page, the DAW and anything else that talks to the FM-1. One FM-1 on USB.
2. PRESETS to **3 AM**. PLAY, so that they nap, and wait ten seconds: then it's saved. Switch off, wait five seconds, switch on. Its counters start at nothing.
3. In a terminal:

```bash
cd ~/Development/zoomies-performance-evidence && ./tools/session.sh first-session
```

(Or with buttons, and the steps below one at a time: `./tools/workbench.sh`, [the Workbench](../workbench/README.md). It writes the same folder.)

It writes a new folder, `sessions/first-session-DATE-TIME/`, and prints where. Leave the window open and play. It asks for numbers every five seconds and does nothing else: no note, no knob, no save, no counter started over.

| When | Do | Type, then Enter |
| --- | --- | --- |
| 0:00 | **3 AM.** Play as you like, keys only, **no knobs**. Two minutes | |
| 2:00 | ENV, then KNOB 2 and KNOB 3 up (LENGTH and TAIL). Long held chords, two minutes | `k` |
| 4:00 | PRESETS back two places to **RUST CLAWS**. Two minutes, keys only | `w` |
| 6:00 | LENGTH and TAIL up, long notes. A minute | `k` |
| 7:00 | PRESETS back two more to **BIG ROOM**. Three minutes, keys only | `w` |
| 10:00 | Pack an **empty** box. Never hold a full one: that writes over it. No empty one, no save | `s` |
| 11:00 | Hands off for a minute | |
| 12:00 | Ask for the FM-1's own log, then stop | `log`, then `q` |

**TURN AGAIN?** After LENGTH or TAIL was moved, PRESETS asks for a second turn, within two and a half seconds. The new place has a LENGTH and TAIL of its own. Leave SEQ alone, or the caught tune comes along.

**Keys only doesn't mean no saves.** A phrase played twice becomes the tune, and that is saved. The ordinary build doesn't count saves, so it can't tell their late blocks from others.

**Heard a click? `c`, at once.** Words help: `c: when the chord changed`. Anything else you type is a note with its time. The times are only a guide.

`log` is the one thing here that changes something on the FM-1: it sets back the longest gap it remembers. So it comes last. Leave it out and all the rest still holds.

**If it stops halfway** (the cable, a crash, a closed window), what it had is kept. It looks for the FM-1 for three minutes and goes on as a new stretch; the two are never added up.

### Handing it over

The recorder ends with a line to paste to Claude. It is this, with the folder in it:

> Read the FM-1 session in FOLDER: summary.md, then log.jsonl. docs/performance/README.md says what the numbers mean. What does it show, and what doesn't it?

For somebody who isn't on this computer, a zip. The first says what would be in it, the second makes it. Neither sends it anywhere:

```bash
./tools/session.sh bundle last
```

```bash
./tools/session.sh bundle last --to ~/Desktop/first-session.zip
```

Your tunes aren't in it unless you name one with `--with`. Your own notes are, as you typed them.

## The second session: when was it late?

The ordinary build counts late blocks but can't say when one came. **The measuring build can.** It has the same music and sound, and more counters. Its packages and checksums are in the pull request this came with.

1. Copy your boxes: `./tools/session.sh backup --to ~/Desktop/boxes`, read what it says at the end (it's in `REPORT.txt` too), and count them against the SAVE screen. Saves should stay; the format is the same.
2. Install `zoomies-measuring.fwsc` ([how, and how to go back](../implementation/DEVICE-AUDITION.md)). It says `FM-1_636900`, like every test build. If it doesn't start: **REC** while switching on. Then `info`, as above: it says `build = measuring` and its commit.
3. The same twelve minutes, and at the end, in BIG ROOM: two minutes for any save still to come, three with nobody touching it (type `quiet`), then an empty box packed, and **that same box** held for two seconds nine times more, 15 seconds apart (`s` each time):

```bash
./tools/session.sh measuring --package PATH/TO/zoomies-measuring.fwsc
```

Then read "Too late, by when" in the summary, and [how far that goes](#from-at-the-same-time-to-because-of).

## Later, if it's worth it

Each is a session of its own, with a name of its own. Switch off and on before each.

- **A clock and notes from outside.** RUST CLAWS, five minutes without, then five with a drum machine's clock coming in. `m` when it starts. The clock goes into the MIDI jack: the recorder wants the USB port to itself.
- **Everything full.** 3 AM, then RUST CLAWS: ALGORITHM, WIDE, METAL, GROWL, LENGTH and TAIL full, five minutes each. Then PRESETS a step every four beats for two minutes.
- **An hour by itself.** `./tools/session.sh an-hour --minutes 60`. BIG ROOM, nobody touching it, the Mac kept awake.
- **One core.** Only if "Cores" ever says 1, or to see how bad that is: `zoomies-measuring-one-core.fwsc`, 3 AM and RUST CLAWS, two minutes each. Fewer notes is meant to happen there. Silence or a restart isn't.

### Two builds against each other

- Measuring only against measuring, ordinary only against ordinary. What measuring costs on an FM-1 is **not known**; the same session on both builds of one commit would show it.
- The same FM-1, power, tune, knobs and minutes. Give `--package` each time. Two test builds have the same name, and only the checksum tells them apart.
- Each one twice, in the order A, B, B, A. If the two A's differ as much as A and B do, there is no difference to report.
- Memory chip: `--chip` only if you have seen which it is. The FM-1 can't say.

## What the numbers mean

The FM-1 works out sound 256 frames at a time, 44,100 a second. So a block has **5,805 µs**. The first core does it with two of the six voices, and the second core does the other four. Then the first waits for the second.

| What it says | What it is | Starts over | Beware |
| --- | --- | --- | --- |
| Load now | The first core's whole block, waiting included, as a share of 5,805 µs, smoothed over some 16 blocks (0.1 s) | Never; it moves | One slow block hardly shows |
| Highest load, for each place | The highest that smoothed number has been | Off and on | Without the place's first second. Stops at 999 |
| Blocks too late, for each place | Blocks still being worked out when they should have been playing | Off and on | Without the first second of all, and of each place. **Counts one, however many were lost.** Stops at 9,999 |
| Times a note had to go | The guard: over 88% it plays a note fewer, down to three; under 65% it gives one back | Off and on | Above 0 means it was tight, even with nothing late |
| Cores | 2, or 1 and why | Off and on | A second core that fails once stays off until then |
| `gap` in the log | The longest its interrupts were off, µs | **When asked** | The recorder asks only for `log` or `--log` |

Only on a measuring build:

| What it says | What it is | Beware |
| --- | --- | --- |
| This vibe, longest block / on average | Where the time went, in µs | Starts over with each place. Each stage's worst is from its own worst block, so they don't add up. "Second core's voices" is how long the first **waited** for it |
| Longest block, for each place | Not smoothed. Over 5,805 is late | Since it was switched on |
| Too late, by when | Every late block, the first seconds too: the first second, a new place's first second, a save (and 8 blocks after), any other time | **When, not why.** Something else that goes wrong during a save is put down to the save |
| Left out, by when | Blocks nobody was asked for, because interrupts were off: an old one played again | Worked out from a clock, to 50 µs |
| Saving | How often, the longest, and the longest from one block to the next | The longest save is all of it, not only the part with interrupts off |

There is no list of single late blocks with their times. There have been one or two a session, and four kinds of moment answer the question with eleven numbers. If "any other time" turns out not to be 0, that is when a list is worth making.

**Who says so.** The summary keeps apart what the FM-1 said, what you said, and what was worked out. A release's commit is looked up from the version it gives, and marked likely, not proved. A measuring build gives its own commit; a `+` after it means the files had been changed. A place nobody visited has no result, and a 0 there is no pass.

## What would be good enough

Guesses, except the first line, until there are figures. If they turn out wrong, move them and say so.

| | Good | Look into it | Not good |
| --- | --- | --- | --- |
| Longest block, outside saves | Under 5,805 µs | Over 5,200 | Over 5,805 |
| Late blocks, not a save | 0 | 1, once | Again in a second session |
| Highest load, as it comes | Under 80% | 80 to 88 | Over 88: notes go |
| Times a note had to go, as it comes | 0 | With everything full | As it comes |
| Cores | 2 throughout | | 1, unless it's the one-core build |
| Restarts, hanging notes | 0 | | Any |

To say 1.6.0-beta1 keeps up would still take: the first session, the measuring session, every one of the nine places for a few minutes, the hour, a clock with MIDI both ways, and both memory chips. One good session says that session was good.

## What is known

As of 30 December 2026.

### The late blocks

**The first figures** were 2 in BIG ROOM, 2 in BLACK FUR and 1 in RUST CLAWS, on [a build from before 1.5's release](../sonic-character/DEVICE.md), with nothing written down about saves. What those five were can't be known any more.

**The measuring session,** 30 December 2026, 21:03. The FM-1 itself says build `measuring`, commit `2b5f735`: 1.6.0-beta1's music, sound and saving, and the counters. 5.2 minutes, 62 readings, none missing, no restart. 3 AM, RUST CLAWS and BIG ROOM, long notes in each.

| Since it was switched on | A save, and 8 blocks after | Any other time, first seconds too |
| --- | --- | --- |
| Blocks too late | **11** | **0** |
| Blocks left out | **39** | **0** |

- **Seen:** 14 saves. Each of the 12 in the recording left out two or three blocks, 12 to 17 ms. Nine of them had a late one. No click was marked.
- **Seen:** the longest block was 4.66 ms, waiting for the second core included, and the longest wait for that core 2.4 ms. A block has 5.8. (Both leave out a place's first second, when nothing was late.)
- **Seen:** interrupts were off for up to 17.4 ms at a time, as the base's own note says of rubbing out 4 KB.
- **So:** neither heavy work nor a stalled core made a block late there. Saves did.
- **Not separated:** the fade and the write always come together. And there is no record of each late block by itself, only the totals every five seconds.
- The quiet stretch was about 35 seconds, not three minutes. The contrast rests on all five minutes: nothing was late outside a save in any of it.

**Just before,** the ordinary recorder on a test build that said only `DEV`. SUNBEAM's knobs rule out 1.4's; which later one it was isn't known. Four recordings, nine minutes, 11 late blocks: eight where the code's own rule puts a save of your place, one at a marked box, two unexplained (one of them between recordings). That match was made after seeing the data.

**Still likely, not shown:** that the release does the same. Its music, sound and saving are the same code, but it hasn't been measured.

#### From "at the same time" to "because of"

"A save" in that table says when. What made it more than that here: blocks were left out, which only happens with interrupts off; and no block was too much work, nor any wait for the second core. What would make it firmer still: the fade alone, without the write, and nothing late; and fewer late blocks when only the time with interrupts off gets shorter.

**A second core that is still on at the end proves little.** If it fails, it stays off until the FM-1 is, so a failure is ruled out. A stall isn't: the first core waits up to 8 ms for it, a block has 5.8, and the ordinary build counts no such waits. Only the measuring build's longest wait can rule that out, for the places it was in.

#### What was worked out before

- "Blocks too late" leaves out the first second of all, and of each place. So nothing it counts is from there.
- On a computer, starting and changing place cost no more than playing does: the dearest block after a change was 1.08 times the dearest around it. A block the second core drops costs up to 1.6 times as much.
- A model of the FM-1's interrupts, with a rub-out anywhere from 8 to 17 ms, this many saves counting a late block:

| Load | 42% | 50% | 60% | 70% | 79% | 88% |
| --- | --- | --- | --- | --- | --- | --- |
| Saves with a late block | 37% | 45% | 62% | 74% | 85% | 92% |
| Blocks lost in each | 1.8 | 1.9 | 2.1 | 2.3 | 2.4 | 2.5 |

### 3 AM, and how hard the others are

The same session, one FM-1, about a minute in each of the first two and nearly three in BIG ROOM:

| | Highest load | Longest block, of 5.8 ms |
| --- | --- | --- |
| 3 AM | **59%** | 3.6 |
| RUST CLAWS | **78%** | 4.7 |
| BIG ROOM | **59%** | 3.6 |

No note had to go, and both cores were at work at every reading. **3 AM isn't the hard one:** it has room, long notes included. RUST CLAWS is the tightest of the three, and fits.

**Not known:** the other six places on this build, every knob full, a clock and MIDI from outside, an hour, one core, and the other memory chip.

The Mac's order doesn't carry over. There 3 AM has the dearest single block of any place, and BLACK FUR is well above RUST CLAWS. The FM-1 has had both the other way round.

### The same render twice, and not the same

Shown. The simulator tells the guard how busy the computer is, so a busy computer drops a note. The same build, played twice with the same hands, differed from second 696 on; the MIDI was the same. With the load held still, 1.6.0-beta1 and this are the same in every sample and every message, over 31 minutes and 22 scripts, guard at work included: `python3 tools/lab/steady.py v1.6.0-beta1 now`.

### If the dip is worth mending

**Being tried: [the trial](TRIAL.md),** with the reasoning, the steps and the way back. On 31 December 2026 the owner played a test build for ten minutes and marked 11 clicks, each with a late block in the same five seconds. That build doesn't say when it saves, so saves are the likely cause, not a proven one.
The base can rub out with interrupts let in between (`FM1B_ERASE_SLICED`). **It has never run on an FM-1**, and it is about the part that keeps your tunes, so it is in one extra measuring build and nowhere else.
It's worth having if "Left out: A save" drops to about nothing, and every box reads back whole, also when it's switched off in the middle of a save. It won't mend the dip by itself: the fade before a save stays, and the silence gets a little longer.

## The tools

| | |
| --- | --- |
| `tools/session.sh NAME` | A session. `summary last` writes the summary again; `--help` for the rest |
| `tools/workbench.sh` | The same recorder with a screen: [the Workbench](../workbench/README.md) |
| `tests/late_test.c` | The model of the interrupts. `late_test odds` prints the table above, `late_test trial` the trial's |
| `tools/measuring_build.py --sliced` | [The trial's](TRIAL.md) other build |
| `python3 tools/lab/steady.py A B` | Are two builds the same instrument? Load held still |
| `sh tools/lab/turns.sh` | What starting, changing place and a dropped block cost on this computer. By itself |
