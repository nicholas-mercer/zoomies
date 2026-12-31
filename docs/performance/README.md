# Does it keep up?

How to find out what an FM-1 did, on which build, and how sure to be of it. **No FM-1 has run any of this yet.** What is known so far, and how, is [at the end](#what-is-known).

## The first session

About 12 minutes, with whatever Zoomies is on the FM-1 now. Nothing to install. 1.6.0-beta1 is best: it's the one with no figures at all.

1. Close the website's Play page, the DAW and anything else that talks to the FM-1. One FM-1 on USB.
2. PRESETS to **3 AM**. Wait a minute, so that it's saved. Switch off, wait five seconds, switch on. Its counters start at nothing.
3. In a terminal:

```bash
cd ~/Development/zoomies-performance-evidence && ./tools/session.sh first-session
```

It writes a new folder, `sessions/first-session-DATE-TIME/`, and prints where. Leave the window open and play. It asks for numbers every five seconds and does nothing else: no note, no knob, no save, no counter started over.

| When | Do | Type, then Enter |
| --- | --- | --- |
| 0:00 | **3 AM.** Play as you like, keys only, **no knobs**. Two minutes | |
| 2:00 | ENV, then KNOB 2 and KNOB 3 up (LENGTH and TAIL). Long held chords, two minutes | `k` |
| 4:00 | PRESETS to **RUST CLAWS**. Two minutes, keys only | `w` |
| 6:00 | LENGTH and TAIL up, long notes. A minute | `k` |
| 7:00 | PRESETS to **BIG ROOM**. Three minutes, keys only | `w` |
| 10:00 | Pack an **empty** box. Never hold a full one: that writes over it. No empty one, no save | `s` |
| 11:00 | Hands off for a minute | |
| 12:00 | Ask for the FM-1's own log, then stop | `log`, then `q` |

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

1. Copy your boxes: `./tools/session.sh backup --to ~/Desktop/boxes`. Saves should stay; the format is the same.
2. Install `zoomies-measuring.fwsc` ([how, and how to go back](../implementation/DEVICE-AUDITION.md)). It says `FM-1_636900`, like every test build. If it doesn't start: **REC** while switching on.
3. The same twelve minutes:

```bash
./tools/session.sh measuring --package PATH/TO/zoomies-measuring.fwsc
```

Then read "Too late, by when" in the summary. That settles [the late blocks](#the-late-blocks).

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
| Too late, by when | Every late block, the first seconds too: the first second, a new place's first second, a save (and 8 blocks after), any other time | Something else that goes wrong during a save is put down to the save |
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

An FM-1 said 2 in BIG ROOM, 2 in BLACK FUR, 1 in RUST CLAWS (highest load 60%, 68%, 79%), on [a build from before 1.5](../sonic-character/DEVICE.md). **That isn't a result for 1.6.** What was saved meanwhile, and how long it played, weren't written down.

**Shown, from the code:**

- They weren't start-up or a place's first second: that counter leaves both out.
- They weren't the second core failing. It was still at work at the end, and one failure turns it off until the FM-1 is.
- A save rubs out 4 KB of the memory with interrupts off all the while: 8 ms as a rule, 17 measured, says the base's own note. A block is 5.8. So **every save that does this loses blocks**, and it adds one late block or none. Zoomies turns the music down first, so it's meant to pass as a short dip.

**Shown, on a computer only:** starting and changing place cost no more than playing does. The dearest block after a change was 1.08 times the dearest around it. A block the second core drops costs up to 1.6 times as much.

**Likely, not shown:** the five were saves. In a model of the FM-1's interrupts, with a rub-out anywhere from 8 to 17 ms, this many saves count a late block:

| Load | 42% | 50% | 60% | 70% | 79% | 88% |
| --- | --- | --- | --- | --- | --- | --- |
| Saves with a late block | 37% | 45% | 62% | 74% | 85% | 92% |
| Blocks lost in each | 1.8 | 1.9 | 2.1 | 2.3 | 2.4 | 2.5 |

Zoomies saves 10 seconds after a change, once a minute at most, so a free session has plenty of them.

**What settles it:** the measuring session. All of them under "A save": it was that. Any under "Any other time": it wasn't, or not only.

### 3 AM

**Nobody knows how hard it is for an FM-1.** On a Mac it isn't the dearest as a rule, but it is the most uneven: half its blocks take under 31 µs, and the dearest takes 96, the most of any place. So its smoothed load can look fine while single blocks don't, and "Longest block" is the number to read.
The Mac's order can't be carried over. It has BLACK FUR well above RUST CLAWS, and the FM-1 had them the other way round.

### The same render twice, and not the same

Shown. The simulator tells the guard how busy the computer is, so a busy computer drops a note. The same build, played twice with the same hands, differed from second 696 on; the MIDI was the same. With the load held still, 1.6.0-beta1 and this are the same in every sample and every message, over 31 minutes and 22 scripts, guard at work included: `python3 tools/lab/steady.py v1.6.0-beta1 now`.

### If it's the saves

Then the thing to try is smaller bites: the base can rub out with interrupts let in between (`FM1B_ERASE_SLICED`). **It has never run on an FM-1**, and it is about the part that keeps your tunes, so it isn't in here.
The trial: two measuring builds that differ in that alone, ten boxes packed on each, A, B, B, A, on an FM-1 whose boxes are backed up. It's worth having if "Left out: A save" drops to about nothing, and every box reads back whole, also when it's switched off in the middle of a save. If the dip can't be heard, it isn't worth the risk.

## The tools

| | |
| --- | --- |
| `tools/session.sh NAME` | A session. `summary last` writes the summary again; `--help` for the rest |
| `tests/late_test.c` | The model of the interrupts. `late_test odds` prints the table above |
| `python3 tools/lab/steady.py A B` | Are two builds the same instrument? Load held still |
| `sh tools/lab/turns.sh` | What starting, changing place and a dropped block cost on this computer. By itself |
