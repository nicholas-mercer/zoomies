# Worlds, a sound of your own, and two new gestures

> **Since 1.10.0-beta1 all of it is the ordinary instrument.** The owner asked for it to go out on 1 January 2027, before anybody had listened to it and before an FM-1 had run
> it. `app/trial.h` has both numbers on. With both at 0 the build is still 1.9.0-beta1's, sample for sample (`tests/trial_test.py`), and that is what the listening page
> below now holds the release against: "the candidate" in it is what is out, and "as it is" is 1.9.0-beta1. Where the rest of this folder says "candidate", "experimental"
> or "only in a trial build", read it as how things stood before that day.

One sprint. It added three things:

1. **New sounds for three places**: BIG ROOM, 3 AM and UNDER THE SOFA. [WORLDS.md](WORLDS.md)
2. **Just the sound**: a small section on the website's Play page that saves the 28 sound knobs of what's playing as a file, and puts such a file on another creation in the
   same place without touching its tune. [RECIPES.md](RECIPES.md)
3. **CHOP and SNAG**: two gestures for a hand on PAWS ON, in time. [PUNCH.md](PUNCH.md)

Also here: what a place, a sound, a creation and a recording each are, who owns them and what they cost ([CONTRACT.md](CONTRACT.md)), and whether SEL could become a
modifier, which it was decided not to build yet ([SEL.md](SEL.md)).

Whoever wrote the new sounds and the two gestures can't hear them. They were chosen by measurement and by what each place is meant to be. Listening is still owed,
and anything here can be taken back: see "Taking one back" below.

## Twenty minutes, by ear

```bash
python3 tools/trial/listen.py && open app/build/trial/listen/index.html
```

Needs `ffmpeg`, `numpy` and `scipy`, and about a minute. It makes one page with fourteen blind pairs: nine for the places (one fixed phrase, the pets one at a time and
dry, and each place's own music) and five for the gestures. In each pair the notes, the seed and the hands are the same. Both clips are brought to the same loudness
with one gain each, and the untouched files are linked under every pair. Which is which is in `key.html`, which the page asks you to open only after copying your answers.
Seeds are 16001 and on, in order: nobody picked them by ear. The ten-minute version is pairs 1, 3, 4, 6, 7, 9, 10 and 12.

The page asks four separate things about a place: does it feel more like what the place is meant to be, can you tell the pets apart, which would you still want after
ten minutes, and which would you rather have. About a gesture: would you reach for it, does it sound meant, does the band come back cleanly, is it tiring.

## Playing them

| What | Command | What it says it is |
|---|---|---|
| The instrument as released | `./build.sh --host`, `--web`, or `./build.sh` | DEV, or its version |
| 1.9.0-beta1's sound, to hold it against | `python3 tools/trial/build.py before --host`, `--web`, or nothing for an FM-1 | TRIAL before |
| Only the three places new | `python3 tools/trial/build.py worlds` | TRIAL worlds |
| Only the two gestures new | `python3 tools/trial/build.py punch` | TRIAL punch |

A trial's FM-1 package is put down in `app/build/trial/fm1/PACKAGES.json` with its commit, size and SHA-256. None is a release.

PAWS ON: FX twice, and FX once more for "in time". White keys 9 to 12 are CHOP and 13 to 16 are SNAG. FX again and they are BLOOM and PUMP.
Asking a cat (hold GLO) about those keys gets their cards.

## A short test with an FM-1, when there is one

Nothing here has run on an FM-1. Fifteen minutes would settle the most:

1. Install the measuring package of this build (`python3 tools/measuring_build.py`) the way any test package is installed.
2. UNDER THE SOFA, zoom all the way up, two minutes. Then 3 AM the same. Read "Highest load" and the late blocks on the Workbench's measuring page. The candidate SOFA
   gives G a plucked string, which cost about 4% more on a computer; whether that matters on the FM-1 is what this step is for.
3. PAWS ON, in time. Hold each of keys 9 to 16 for two bars. Does CHOP land on the beat? Does SNAG's first time round come straight away? Let go: is there a click?
4. Hold SNAG and press PLAY. Hold CHOP and press HOME. Nothing should hang on.
5. Install the release again.

## The checkpoints

Each commit builds for the computer and for the FM-1 by itself, and the ordinary build is the same instrument after every one of them.

| | Commit | Needs | Taking it out |
|---|---|---|---|
| 1 | Candidate sounds for three places, behind a switch | nothing | Revert it and 2 together: 2's tests build with the switch |
| 2 | CHOP and SNAG, behind the same switch; the test that the ordinary build is untouched; experimental packages in CI | 1 (the switch, `tools/trial/`) | Revert alone. The candidate places stay |
| 3 | Just the sound: recipes on the Play page | nothing in 1 or 2 | Revert alone. It is website code and one block of `app/web.c`, which no FM-1 build compiles |
| 4 | The listening page and these documents | 1 and 2 for the listening page | Revert alone |

## What it costs

Built, not measured on an FM-1. The package sizes are the build's own report (`sizes.json`). **The table is from before the release:** since 1.10.0-beta1 the ordinary build is
the column headed "TRIAL finalist", and "this branch, ordinary" is what `python3 tools/trial/build.py before` makes.

| | `main` (d1b88da) | this branch, ordinary | TRIAL finalist |
|---|---|---|---|
| Image | 242,732 B | 242,732 B | 245,388 B (+2,656) |
| RAM, code | 3,668 of 32,768 B | 3,668 | 3,668 |
| RAM, data and bss | 51,056 of 98,304 B | 51,056 | 51,136 (+80) |
| Pool | 264,460 of 344,064 B | 264,460 | 264,460 |

CHOP and SNAG take 84 bytes of state and no buffer: SNAG reads the echo's own second of memory. On a computer a block costs the same with either held as with nothing
held (47, 54 and 70 microseconds in three places, to within one). The candidate places cost the same as today's within the noise of a computer's clock, except the SOFA's,
about 4% more. What an FM-1 makes of that is not known. The last numbers from a real FM-1 are 1.6's ([docs/performance](../performance/)), where 3 AM, the heaviest
place, had room; nothing since has been measured on one.

## Taking one back

- **A place:** clear its bit in `TRIAL_WORLDS` in `app/trial.h` (1 BIG ROOM, 2 3 AM, 4 UNDER THE SOFA). It has the sound it had in 1.9.0-beta1 again.
- **The gestures:** `TRIAL_PUNCH` to 0. BLOOM and PUMP are on their keys in time too, as before. Take their rows out of the manual.
- Either is a new release with its own number, and `tests/trial_test.py` has the numbers it expects in one line.

The recipes are website code: revert their commit.

## Where the roadmap stands

| Phase | State |
|---|---|
| 1. What is what, and what it costs | Done: [CONTRACT.md](CONTRACT.md) |
| 2. Places with a character of their own | Three new sounds, measured, released in 1.10.0-beta1 unheard. RAINY WINDOW untouched. TOY BOX only tested |
| 3. A sound of your own | Built and tested in a real browser, same place only. A shelf of three sketches nobody has listened to (since: two, listened to and kept, [here](../trust-and-share/RECIPES.md)) |
| 4. Expressive performance | Two gestures, tested, released in 1.10.0-beta1 unheard. A third was considered and not built. SEL as a modifier: evaluated, not built |
| 5. Hand-over | This folder, one listening page, one pull request, and 1.10.0-beta1 |

What came after, with no new sound in the instrument: [a sound you can trust and share](../trust-and-share/README.md).
