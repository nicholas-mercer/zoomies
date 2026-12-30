# Version 1 candidate

> **A record of 29 December 2026, before the site went up.** Some of it has been overtaken: GitHub has built FM-1 packages since, the website is live, and the version aimed at is now 1.1.0.
> [V1.1-PASS.md](V1.1-PASS.md) has where things stand.

29 December 2026, on `feat/m1-sound-and-yarn`, on top of `04a3626`, not committed. fm1-base is still pinned at `7bc43d4`, unchanged.

**It is a candidate for trying, not a release.** It has run in the simulator and the browser. It has never been on an FM-1, and **there is no FM-1
package with these changes in it yet**: the chip's compiler doesn't run on this Mac, and GitHub, which makes one for every push, last made one from
`04a3626`. If you were told that FM-1 builds work, that was the RemoteFM1 package, which is another thing.

## What changed

- **A caught loop is really caught.** The part of the song and who rests in it are held too. Before, the song went on rearranging it.
- **What you keep comes back.** Boxes, undo and power-off now keep each note's loudness, the yarn, and where the chances are. Before,
  those were made up again from the seed, which gave another tune.
- **Undo covers more:** a box packed over, a creation from a computer, yarn thrown into a caught loop.
- **A save that fails says so,** tries three more times, and loses nothing meanwhile. Saves of your place are at least a minute apart while playing.
- **MIDI:** no hanging notes with a slow or unplugged computer. One clock leads at a time. Start lands on the downbeat at slow tempos
  (it could be beats out). When a clock goes away its tempo stays, and the screen says that same tempo.
- **The household:** the pets get to know you, and their moods nudge the music a little.
- **Files:** a creation to and from a computer over USB.
- **A sum gone wrong in the sound** (not a number) now ends in a moment's silence, not for good.

The screen was then redrawn for reading: [UI-POLISH.md](UI-POLISH.md).

Then the help and the words: [HELP-UX.md](HELP-UX.md). Then the public side: a website with a Play page that saves and opens creations, four examples, and
the guides. [PUBLIC-V1-HANDOFF.md](PUBLIC-V1-HANDOFF.md) goes through that, and the instrument did not change for it.

The first minute, every control, the household's rules and how to keep and share are in [MANUAL.md](MANUAL.md).

## The household, in short

| | |
| --- | --- |
| Getting to know you | 0 to 1000 each, never down. The same act counts once in 15 seconds, at most 2 a minute each, and time only while you are there |
| Mood | Starts friendly at each power-on, passes in minutes, never below "ordinary, a bit put out" |
| In the music | Only when a new round of chords starts. Pancake: your yarn stays longer. Zed: tidier. G: a step up at the end of the round. Mr. Pickles: a livelier drop |
| How much | With all four at their happiest, over 120 tunes: 2% more notes overall, 5% at most in one |
| To keep it out | Catch the loop, or hold SEL for good |

## What a creation brings back, and what it does not

| Brings back | Does not |
| --- | --- |
| Every note, its loudness and place, yarn already in the loop, leaps and stutters, the part of the song, who is in bed | Yarn still in the air, held keys, a drop under way, echoes still ringing |
| All 32 controls, ZOOMIES, vibe, tempo, key, mood, swing, octave | Where in the bar it was; how well the pets know you; whether it starts asleep |

Caught, it goes round note for note. Not caught, it starts the same and then wanders its own way.

## What was checked

| Command | What it makes | Result on this Mac |
| --- | --- | --- |
| `./tests/run_tests.sh` | | All passed, 34 seconds |
| `./tests/run_site.sh` | The website, `app/build/site` | All 39 checks passed |
| `./build.sh --host` | The simulator | Built |
| `./build.sh --web` | The browser version, `app/build/emu` | Built, `app.wasm` 259,532 bytes |
| `./build.sh --rfm1` | For the RemoteFM1 app. Not for an FM-1 | Built, 330,429 bytes. Not opened in RemoteFM1 |
| `./build.sh` | **For an FM-1**, `app/build/zoomies.fwsc` | **Fails:** no chip maker's SDK here. No package was made |
| `./build.sh --release 1.0` | A release for an FM-1 | Refuses, as it should: no `install` page |

What those tests cover:

- **Music:** 150 tunes in 5 moods at 6 ZOOMIES settings, and 200 whole songs with random handling: in the mood, on the grid, three notes at most.
- **Keeping:** 240 caught loops, with yarn, chances and short leashes, compared event for event after a file round trip. From their
  seed alone 239 would have been another tune, so the comparison means something.
- **Flash:** the power cut at every page of a box save gives the old boxes or the new ones, whole, with fm1-base's own storage code on a
  pretend chip. Saves made by the build before this one open.
- **Bad files:** 1,764 damaged ones refused, and 60,000 with nonsense under a good checksum refused or harmless.
- **MIDI:** 48 slow computers, 40 pulled cables, clocks from 40 to 240 with jitter, two clocks at once, Start, Stop, Continue.
- **Sound:** levels, peaks and offset at both ends of every control in all eight vibes, controls thrown about, nonsense put in. **This says
  it is safe, not that it is good, or that every control does something you would notice.**
- **The app:** 16 simulator scripts, every help card, and files over the real USB protocol against the simulator.
- **By hand:** it ran in the browser at 7 to 8% of this Mac, and opened old saves there. Files went in and out through the companion page's
  own code. The changed screens were looked at for clipping.
- **Memory and undefined behaviour:** the save, household, MIDI and one vibe's sound tests are clean under the compiler's sanitizers, leaving
  out fm1-base's shift of a negative number and, for the sound, the deliberate nonsense turned into a whole number.

| In flash | Bytes | Room |
| --- | --- | --- |
| Your place | 196 | 3,840 |
| Sixteen boxes | 2,968 | 3,840 |
| The household | 32 | 3,840 |
| A creation as a file | 196 | |

Not measured: size in the FM-1's flash (581 KB there is), memory, and processor load.

![Caught](img/caught.png) ![Boxes](img/boxes.png) ![The household](img/household.png)

## In the way of a release, worst first

1. **It has never run on an FM-1.** [HARDWARE-TEST-TONIGHT.md](HARDWARE-TEST-TONIGHT.md) is the list.
2. **Saving stops the sound for a moment on an FM-1.** Nobody has heard how that sounds. It could mean a change before anyone else gets it.
3. **It has not been compiled for one.** GitHub does that on the next push. It is also the first time these tests meet Linux and gcc.
4. **How good it sounds is not something the tests can say.** Whether the eight vibes are equally good, whether the moods come across as charm or as a
   mistake, and whether the drop is too loud on headphones, only ears can.
5. **There is no address,** so there is no install page, so a release build refuses.
6. **Signing needs the repository public.** Before that, decide which email address the commits should show.

[PUBLISHING.md](PUBLISHING.md) has the go or no-go list and the steps.

## Known, and left for later

- **Drift** (controls that move by themselves) and **QR sharing** are not in version 1. [PLAN.md](PLAN.md) says why. Nothing in the firmware pretends.
- **Eight vibes,** not twelve.
- **Song Position** from a clock is not followed: Continue goes on from where Zoomies was.
- **A clock that pauses for a moment** without stopping pulls the tempo down for up to eight beats.
- **Undo is one step.**
- **fm1-base's own companion page says "the flash refused"** for any file that is turned away. Zoomies' own screen and our Play page give the real reason.
- **An FM-1's screen reader** looks for its words at an address that is not up yet, and spells things its own way until it is. The website has its own copy.
