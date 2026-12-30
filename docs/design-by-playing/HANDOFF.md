# Handoff: design music by playing

**An experimental candidate, as a draft.** Not merged, tagged or released. The live site and its installer are as they were, at 1.3.0-beta1. Branch `feat/design-by-playing`, from `main` at `26194ca`.

What it's for, what the reference taught us, two architectures compared, how it works, and the control map: [DESIGN.md](DESIGN.md). Decisions and checks as they happened: [LEDGER.md](LEDGER.md). What to listen for: [AUDITION.md](AUDITION.md). With another synth: [EXTERNAL.md](EXTERNAL.md).

## Four kinds of true

Keep these apart. **Whoever built this can't hear it**, and nothing here has run on an FM-1.

| | |
| --- | --- |
| **Built** | The five parts below |
| **Measured** | Events, on this computer: what is played, when, how much changes. Never whether it's good |
| **Meant** | Every word about how something sounds or feels |
| **Not done** | Listening. An FM-1. A MicroFreak. Load, stack and long runs on the real thing |

What the owner has said about the device is about 1.3.0-beta1, not this: he has installed and played it, "things sound very cool, but fresh ideas sometimes feel too similar". No figures came with it.

## What was built

1. **Beginnings.** A seed picks the rhythm's family, the tune's contour, four lengths, how many chords and how long each, what G and Zed do, how the chords are played, who begins and where in the song: each apart from the others, from what the place allows (`app/music/worlds.h`).
2. **Development you steer.** Four patterns, each with its own length and TANGLE. 0 locks. A step changes just before it's heard. Zed brings small changes home. SEQ holds everything and makes it home; holding SEQ goes back.
3. **Playing together.** G can go by Pancake's accents, Zed can follow him. Each part has its own accents and a small, fixed place in the beat. No random timing. Chords have a velocity now: in our own sound, and over MIDI, where it was always 90.
4. **Listening.** One phrase is exploring: it sounds, is answered, and fades. The same phrase twice is meant: it becomes the tune, it's said on the screen, and HOME undoes it.
5. **From outside.** Notes over USB or the MIDI jack are yarn: bounded, one keyboard at a time, never the tempo or the key. What goes out is as dependable as before: channels per player, lengths, velocities, and the end of every note.

The screens, pages and gestures are where they were. New: **hold a pet's black key and turn TANGLE or LEASH** for that one alone. So that a hold can mean that, black keys 1 to 4 act when you let go. TANGLE, LEASH, SEQ and the white keys mean slightly more than they did, and the help says so.

`band.c`, `manners.h`, the loop, its ways and the looks are gone: 24 files under `app/`, 1,942 lines in and 3,350 out. The music's memory went from 1,952 to 1,184 bytes.

## What was measured

### Are fresh tunes less alike?

`python3 tools/listen/study.py held`: seeds 8001 to 8024, eight places, 128 bars, first looked at when the engine was done. Two controls: *stable* is one tune over and over, *shuffled* is our own notes at any time. A build should be different between tunes **and** hold together within one, so neither end is the goal.

| | Before | Now | Stable | Shuffled |
| --- | --- | --- | --- | --- |
| Two tunes: same rhythm | 0.31 | 0.24 | 1.00 | 0.19 |
| Two tunes: same bass rhythm | 0.61 | 0.23 | 1.00 | 0.12 |
| The most alike of 24, rhythm | 0.60 | 0.58 | 1.00 | 0.33 |
| Notes in a bar, spread between tunes | 0.71 | 1.65 | 0 | 1.43 |
| Height, spread in semitones | 2.4 | 3.8 | 0 | 3.8 |
| Ways to begin, of 24 | 1.1 | 7.0 | 1 | 3.0 |
| A bar was heard in the last four | 0.42 | 0.55 | 0.53 | 0.13 |
| Rubs against the chord on a beat | 0.06 | 0.06 | 0.09 | 0.15 |

**So:** who begins, what the bass does and how busy it is now differ a lot between tunes; within a tune more comes back. **But the tune's rhythm alone improved only a little, and there is nearly always one other tune with a similar one.** By place, the closest pair got *more* alike in BIG ROOM (0.62 to 0.75), SUNBEAM (0.51 to 0.55) and RAINY WINDOW (0.51 to 0.56), and less alike in the other five.

An earlier version of the engine was looked at with seeds 7001 to 7024. After that every place was brought back to its own height and fullness, because G's tune under the sofa had come out ten semitones higher and Zed two to five times as busy as in the build the owner likes. The table above is from other seeds, and from after that.
It is still fuller than before: a tune has about the same notes, Zed about one and a half to two times as many in most places, and chords are struck more often in the quiet places.

### Does a knob do what it says?

`tests/music_test.c`, run with the address and undefined-behaviour sanitizers:

- TANGLE 0, 15, 40, 60, 100: on average 0, 0.5, 2.6, 5.9 and 37 of 64 steps are away from home. From 60 back to 10, 48 bars bring that from 903 steps in all to 49.
- 567 of 567 parts kept and opened elsewhere go on note for note for 24 bars. 240 creations come back whole, 226 of them with odd lengths.
- Any key, any mood, any length, knobs moved mid-bar, everybody in bed, and the tick counter going round: always something sensible, never out of bounds.

### MIDI

- 0 notes left on after 40 pulled cables, and with 12 slow computers. Clocks from 40 to 240 followed.
- A storm of four million notes a minute: 16 a second get through. Its own notes sent straight back: 0 of 300 taken for a visitor's. Half a second late: 328 of 744. That can't be told apart, only bounded.

### Cost, on a Mac

The heaviest tick of music: 1.25 µs before, 0.17 now. A block of sound on average: between 10% less (LASER POINTER) and 15% more (SUNBEAM) than before, as there is more or less to play. The sound engine, its rate and its six voices are as they were. **An FM-1's own figures are not known.** The 51 to 75% written down once belong to older builds.

## What a save is

Three things that are easily mixed up:

- **SEQ freezes the patterns.** With lengths of 12 and 16 they go on sliding against each other, exactly.
- **Nothing loops an excerpt.** That would have to cut a pattern somewhere, so it isn't offered.
- **A box keeps a starting point:** the patterns, homes, lengths, chords, where each one is at the start of the bar, and the bar count luck goes by. Caught, it's the same notes for good. Not caught, it goes on from there, the same way each time you open it.

Not kept: yarn in the air, echoes, held keys, a drop under way.

**It starts clean, once.** Format 5; nothing older opens. The first start over an older Zoomies says A FRESH START and writes two of its own objects anew: what was playing, and the sixteen boxes, now empty. The household stays, and nothing else on the FM-1 is touched. [All of it](../implementation/COMPATIBILITY.md), with the tests that were retired and why.

## The comparison page

```sh
sh tools/listen/make.sh        # a minute. Then app/build/listen/index.html
```

It's made here and not in the repository (half a gigabyte). Both builds through the same renderer, same seeds, each clip as it came and at one loudness, with the exact words it was made with. Eight places with four fresh tunes each; one idea held, gentle and strong; lengths against each other and back; the same notes flat and played; a phrase shown once and twice; the MIDI alone through one plain sound, with the shuffled control; four ten-minute runs, and an hour of each in numbers.

## Only the owner can do

1. Listen: [AUDITION.md](AUDITION.md). **Installing it empties the boxes.** Save them from the Play page first if there's anything in there.
2. Load, stack and late blocks: [FM1-MEASURING.md](../implementation/FM1-MEASURING.md), with the measuring packages of the same commit.
3. A keyboard into the FM-1, and the FM-1 into a MicroFreak through the Mac: [EXTERNAL.md](EXTERNAL.md).

## Left for later, on purpose

- **The sound.** The "8-bit" impression is about the voices, and nothing here claims to help it.
- **More rhythms for BIG ROOM, SUNBEAM and RAINY WINDOW,** if listening agrees with the numbers.
- Velocity curves, choosing an input channel, note-in off, pitch bend, controllers, MPE.
- After some 250 days without a break the tick counter goes round, and the beat may land elsewhere in the bar. Nothing else happens.
- Provisional, and easy to change: Zed is needed for tidying up; a key in a caught tune stays; the third new idea is always the first one again.

## Builds

The page was made at `0e97bfa`. `app/` last changed in `096fe4c`, which only took out three C library calls the FM-1 doesn't have; the four kept creations play event for event as before it.
The packages come from the pull request's newest "Test and build" run, under Artifacts: `zoomies-fm1-test-build` and `zoomies-fm1-measuring-builds`. A package belongs to the commit that run names. Write it down with whatever you find.
