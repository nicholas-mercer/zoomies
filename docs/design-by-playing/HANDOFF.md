# Handoff: design music by playing

**Released as 1.4.0-beta1** on 30 December 2026, on the owner's word, after he had installed the test build on his FM-1. What follows was written before that. Branch `feat/design-by-playing`, from `main` at `26194ca`.

What it's for, what the reference taught us, two architectures compared, how it works, and the control map: [DESIGN.md](DESIGN.md). Decisions and checks as they happened: [LEDGER.md](LEDGER.md). What to listen for: [AUDITION.md](AUDITION.md). With another synth: [EXTERNAL.md](EXTERNAL.md). What a new voice has to do: [SOUND.md](SOUND.md). Measuring it: [LAB.md](LAB.md). What was suggested, checked: [LEADS.md](LEADS.md).

## Where it stands: ready for host-side sound prototyping; hardware qualification pending

| | Evidence | Not certain | Next |
| --- | --- | --- | --- |
| **Ideas, and a say in them** | [Tested, line by line](DESIGN.md#where-each-of-those-stands). "New" ideas are new: 738 of 1,728 weren't | Whether they're *good*. Whether the quiet places are too full | You listen: [the page](AUDITION.md) |
| **Catching and keeping** | 567 of 567 parts go on note for note after opening, with odd lengths | | |
| **Hands and cables** | Black keys on the press; notes in from the jack only until you say otherwise; every note ends, in storms and pulled cables | No real keyboard, no MicroFreak | [EXTERNAL.md](EXTERNAL.md), an evening |
| **What a voice has to do** | Written down and tried: gates, taking over, silence, knobs. A second, tiny sound plays the same music | It's been tried with one real voice only | [The next round](SOUND.md#the-next-round-cheap-things-to-try-in-this-order) |
| **The lab** | 16 checks of its own measures. It finds both clicks in the old code, and none in the new | In a full mix it can miss a click of up to 0.3 of full scale | |
| **Screens and gestures** | The simulator's scripts and pictures. No page moved | How a held key feels | On the FM-1 |
| **Builds** | [Below](#builds) | | |
| **On an FM-1** | It installs, starts and plays on one. BIG ROOM: 56% at the highest, two late blocks | Every other place, long runs, stacks | [DEVICE.md](DEVICE.md) |

## What this sprint changed

1. **Three things that weren't as said.** New ideas often weren't. One key hammered became the tune. Black keys waited for you to let go on every page.
2. **Rhythms.** Four of the nine families were nearly one rhythm each. They have room now, and in 16 to 48 of 100 ideas, by place, you'd get something else.
3. **Whose notes count.** Hold FX: the jack, the jack and USB, nobody.
4. **Two clicks and a note that wouldn't stop,** gone: [LAB.md](LAB.md#what-it-found). Otherwise the sound is what it was: no tone was changed.
5. **The lab, the contract, and a short page to listen to.**

## Four kinds of true

Keep these apart. **Whoever built this can't hear it.**

| | |
| --- | --- |
| **Built** | The five parts below |
| **Measured** | Events, on this computer: what is played, when, how much changes. Never whether it's good |
| **Meant** | Every word about how something sounds or feels |
| **Not done** | Listening. An FM-1. A MicroFreak. Load, stack and long runs on the real thing |

What the owner has said about the device is about 1.3.0-beta1, not this: he has installed and played it, "things sound very cool, but fresh ideas sometimes feel too similar". No figures came with it.

## What was built, before that

1. **Beginnings.** A seed picks the rhythm's family, the tune's contour, four lengths, how many chords and how long each, what G and Zed do, how the chords are played, who begins and where in the song: each apart from the others, from what the place allows (`app/music/worlds.h`).
2. **Development you steer.** Four patterns, each with its own length and TANGLE. 0 locks. A step changes just before it's heard. Zed brings small changes home. SEQ holds everything and makes it home; holding SEQ goes back.
3. **Playing together.** G can go by Pancake's accents, Zed can follow him. Each part has its own accents and a small, fixed place in the beat. No random timing. Chords have a velocity now: in our own sound, and over MIDI, where it was always 90.
4. **Listening.** One phrase is exploring: it sounds, is answered, and fades. The same phrase twice is meant: it becomes the tune, it's said on the screen, and HOME undoes it.
5. **From outside.** Notes at the MIDI jack, and over USB if you hold FX, are yarn: bounded, one keyboard at a time, never the tempo or the key. What goes out is as dependable as before: channels per player, lengths, velocities, and the end of every note.

The screens, pages and gestures are where they were. New: **hold a pet's black key and turn TANGLE or LEASH** for that one alone. So that a hold can mean that, black keys 1 to 4 act when you let go on that page. TANGLE, LEASH, SEQ and the white keys mean slightly more than they did, and the help says so.

`band.c`, `manners.h`, the loop, its ways and the looks are gone: 24 files under `app/`, 1,942 lines in and 3,350 out. The music's memory went from 1,952 to 1,184 bytes.

## What was measured

### Are fresh tunes less alike?

`python3 tools/listen/study.py held`: seeds 12001 to 12024, eight places, looked at for the first time when the rhythms were done. *Stable* is one tune over and over, *shuffled* our own notes at any time: a build should differ between tunes **and** hold together within one, so neither end is the goal.

| | Released | The draft before | Now |
| --- | --- | --- | --- |
| Two tunes: same rhythm | 0.30 | 0.23 | 0.23 |
| Two tunes: same bass rhythm | 0.60 | 0.24 | 0.23 |
| The most alike of 24, rhythm | 0.60 | 0.53 | 0.50 |
| Ways to begin, of 24 | 1.1 | 8 | 8 |
| A bar was heard in the last four | 0.42 | 0.51 | 0.51 |

**The three weak places** were BIG ROOM, SUNBEAM and RAINY WINDOW, where the closest pair had got *more* alike than in the released build. Now it's less alike in all eight: 0.62 to 0.57, 0.45 to 0.43, 0.47 to 0.46. In the last two that is hardly anything.

`python3 tools/listen/variety.py` looks at one thing at a time (seeds 11001 to 11480, rooms of 24). Tunes whose rhythm has a near twin: 12% before, 6% now. BIG ROOM 11 to 4, SUNBEAM 6 to 3, RAINY WINDOW 12 to 9, TOY BOX 24 to 11, LASER POINTER 20 to 7. No tune has a twin in everything at once. **Not better:** bass rhythms with a twin 61%, and how fast the chords move 97%. There are few of those by design. A tenth family of rhythms was tried and dropped: 6 to 5%, and more notes for it.

**It's fuller than the released build, and more than was said before.** Notes a bar, released then now: Zed in RAINY WINDOW 0.9 and 2.9, 3 AM 1.1 and 3.3, SUNBEAM 1.0 and 2.2, BLACK FUR 1.0 and 2.0, BIG ROOM 2.7 and 4.4; the tune in RAINY WINDOW 1.8 and 3.1; Mr. Pickles in RAINY WINDOW and BLACK FUR 0.4 and 0.9. (The last handoff said one and a half to two times. On these seeds it's about three in two places.) Nothing was turned down: that's for you to hear, and the page has it both ways.

### Does a knob do what it says?

`tests/music_test.c`, run with the address and undefined-behaviour sanitizers:

- TANGLE 0, 15, 40, 60, 100: on average 0, 0.5, 2.6, 5.9 and 37 of 64 steps are away from home. From 60 back to 10, 48 bars bring that from 903 steps in all to 49.
- 567 of 567 parts kept and opened elsewhere go on note for note for 24 bars. 240 creations come back whole, 226 of them with odd lengths.
- Any key, any mood, any length, knobs moved mid-bar, everybody in bed, and the tick counter going round: always something sensible, never out of bounds.

### MIDI

- 0 notes left on after 40 pulled cables, and with 12 slow computers. Clocks from 40 to 240 followed.
- A storm of four million notes a minute: 16 a second get through. As it comes, notes over USB don't count at all. With USB on, its own notes sent straight back: 0 of 385 taken for a visitor's; half a second late, 376 of 849. That can't be told apart, only bounded, or switched off.
- The queues, as full as hands could make them: 9 of 16 events in a tick, 12 of 24 waiting.

### Cost, on a Mac

The heaviest tick of music: 1.25 µs before, 0.17 now. A block of sound on average: between 10% less (LASER POINTER) and 15% more (SUNBEAM) than before, as there is more or less to play. The sound engine, its rate and its six voices are as they were. **An FM-1's own figures are not known.** The 51 to 75% written down once belong to older builds.

## What a save is

Three things that are easily mixed up:

- **SEQ freezes the patterns.** With lengths of 12 and 16 they go on sliding against each other, exactly.
- **Nothing loops an excerpt.** That would have to cut a pattern somewhere, so it isn't offered.
- **A box keeps a starting point:** the patterns, homes, lengths, chords, where each one is at the start of the bar, and the bar count luck goes by. Caught, it's the same notes for good. Not caught, it goes on from there, the same way each time you open it.

Not kept: yarn in the air, echoes, held keys, a drop under way.

**It starts clean, once.** Format 5; nothing older opens. The first start over an older Zoomies says A FRESH START and writes two of its own objects anew: what was playing, and the sixteen boxes, now empty. The household stays, and nothing else on the FM-1 is touched. [All of it](../implementation/COMPATIBILITY.md), with the tests that were retired and why.

## To hear it, and to measure it

```sh
sh tools/listen/short.sh
```
```sh
python3 tools/lab/lab.py quick
```

The first makes 40 clips, `app/build/listen-short/index.html`, and `manifest.json` with the words, seed, commit and checksum of each. Seeds are taken in order, the first where the builds play different notes; nothing else was looked at, and it refuses to put two clips side by side that are the same.
The second is [the lab](LAB.md). Neither is in the repository: 160 MB.

## Only the owner can do

1. Listen: [AUDITION.md](AUDITION.md). **Installing it empties the boxes.** Save them from the Play page first if there's anything in there.
2. Load, stack and late blocks: [FM1-MEASURING.md](../implementation/FM1-MEASURING.md), with the measuring packages of the same commit.
3. A keyboard into the FM-1, and the FM-1 into a MicroFreak through the Mac: [EXTERNAL.md](EXTERNAL.md).

## Left for later, on purpose

- **The sound.** The "8-bit" impression is about the voices, and nothing here claims to help it.
- Velocity curves, choosing an input channel, pitch bend, controllers, MPE.
- After some 250 days without a break the tick counter goes round, and the beat may land elsewhere in the bar. Nothing else happens.
- Provisional, and easy to change: Zed is needed for tidying up; a key in a caught tune stays; every third night, one of them goes back to its first idea.

## Builds

`fea9c93`: all four jobs of "Test and build" passed, twice: the instrument's tests and the lab, the website with sharing and playing, Vercel's build, and the FM-1's. The packages and their checksums: [DEVICE.md](DEVICE.md#the-files). What comes after that commit is documents.

### Size

As the FM-1 build counts it.

| | Released (`26194ca`) | The draft before (`3667f14`) | Now | There is |
| --- | --- | --- | --- | --- |
| Flash | 240,524 | 214,988 | 216,632 | 581 KB |
| RAM | 48,872 | 46,616 | 46,856 | 98,304 |
| Pool | 210,348 | 211,212 | 211,212 | 344,064 |

The most the music may do in a tick is bounded: 32 steps, 16 events, 24 waiting. The most the *sound* takes in a block on an FM-1 isn't known. On a Mac the two mended clicks cost nothing that can be told from one run to the next.

