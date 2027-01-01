# Worlds, a sound of your own, and two new gestures

One sprint, one draft pull request, nothing released. It adds three things, and each waits for somebody's ears before it becomes anything:

1. **Candidate sounds for three places**: BIG ROOM, 3 AM and UNDER THE SOFA. Only in experimental builds. [WORLDS.md](WORLDS.md)
2. **Just the sound**: a small section on the website's Play page that saves the 28 sound knobs of what's playing as a file, and puts such a file on another creation in the
   same place without touching its tune. This one is ordinary website code and is on in every build of the site. [RECIPES.md](RECIPES.md)
3. **CHOP and SNAG**: two gestures for a hand on PAWS ON, in time. Only in experimental builds. [PUNCH.md](PUNCH.md)

Also here: what a place, a sound, a creation and a recording each are, who owns them and what they cost ([CONTRACT.md](CONTRACT.md)), and whether SEL could become a
modifier, which it was decided not to build yet ([SEL.md](SEL.md)).

**The ordinary build is 1.9.0-beta1's instrument, sample for sample.** `tests/trial_test.py` proves it on every change: the whole simulator against the tag, 49 minutes of
music, every sample and every MIDI message. The FM-1 package built from this branch is the same size to the byte as the one built from `main`. No firmware version was
added, no save format changed, and nothing was flashed to anybody's FM-1.

Whoever wrote the candidate sounds and the two gestures can't hear them. They were chosen by measurement and by what each place is meant to be. Every subjective
choice in this folder is provisional until the owner has listened.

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
| The ordinary instrument, to hold the others against | `./build.sh --host`, `--web`, or `./build.sh` | DEV |
| Everything experimental, in the simulator | `python3 tools/trial/build.py finalist --host` | TRIAL finalist |
| The same in a browser | `python3 tools/trial/build.py finalist --web`, then serve `app/build/trial/web/finalist/app/build/emu` | a banner across the top of the page, and its tab |
| The same for an FM-1 | `python3 tools/trial/build.py finalist` | TRIAL finalist, on the Workbench and the website |
| Only the three places | `python3 tools/trial/build.py worlds` | TRIAL worlds |
| Only the two gestures | `python3 tools/trial/build.py punch` | TRIAL punch |
| The finalist, timing itself | `python3 tools/trial/build.py finalist --measuring` | TRIAL finalist, build=measuring |

Each FM-1 package is put down in `app/build/trial/fm1/PACKAGES.json` with its commit, size and SHA-256. CI builds all four on every push that touches the instrument and
keeps them as the artifact `zoomies-fm1-EXPERIMENTAL-trial-builds`; the browser version is `zoomies-browser-EXPERIMENTAL-trial-finalist`. None of them is a release, none
is on the website, and the web installer doesn't offer them.

In a trial with the gestures: FX twice for PAWS ON, FX once more for "in time". White keys 9 to 12 are CHOP and 13 to 16 are SNAG. FX again and they are BLOOM and PUMP,
as always. Asking a cat (hold GLO) about those keys gets the new cards.

The website's new section needs no trial: `sh tests/run_site.sh`, serve `app/build/site`, switch Zoomies on, and scroll to "Just the sound" under Keep and share.

## A short test with an FM-1, when there is one

Nothing here has run on an FM-1. Fifteen minutes would settle the most:

1. Install `zoomies-trial-finalist-measuring.fwsc` the way any test package is installed. The Workbench should say TRIAL finalist.
2. UNDER THE SOFA, zoom all the way up, two minutes. Then 3 AM the same. Read "Highest load" and the late blocks on the Workbench's measuring page. The candidate SOFA
   gives G a plucked string, which cost about 4% more on a computer; whether that matters on the FM-1 is what this step is for.
3. PAWS ON, in time. Hold each of keys 9 to 16 for two bars. Does CHOP land on the beat? Does SNAG's first time round come straight away? Let go: is there a click?
4. Hold SNAG and press PLAY. Hold CHOP and press HOME. Nothing should hang on.
5. Install the ordinary package again.

## The checkpoints

Each commit builds for the computer and for the FM-1 by itself, and the ordinary build is the same instrument after every one of them.

| | Commit | Needs | Taking it out |
|---|---|---|---|
| 1 | Candidate sounds for three places, behind a switch | nothing | Revert it and 2 together: 2's tests build with the switch |
| 2 | CHOP and SNAG, behind the same switch; the test that the ordinary build is untouched; experimental packages in CI | 1 (the switch, `tools/trial/`) | Revert alone. The candidate places stay |
| 3 | Just the sound: recipes on the Play page | nothing in 1 or 2 | Revert alone. It is website code and one block of `app/web.c`, which no FM-1 build compiles |
| 4 | The listening page and these documents | 1 and 2 for the listening page | Revert alone |

## What it costs

Built, not measured on an FM-1. The package sizes are the build's own report (`sizes.json`).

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

## Making a candidate the real thing

Nothing here switches itself on. To promote, after listening:

1. **A place.** Copy the chosen row of `app/trial/worlds.h` over that place's row in `app/vibes.h`, clear its bit in `tools/trial/build.py`'s names, and delete the
   row. `tests/trial_test.py` will then fail against 1.9.0-beta1, as it should: move its `BEFORE` to the release that carries the change, in that release's own
   pull request. Say in the release notes which kept creations sound different ([WORLDS.md](WORLDS.md) has the list). Recipes made before will say the place has
   changed since.
2. **A gesture.** Decide where it lives first: today the trial borrows BLOOM's and PUMP's keys while "in time" is on, which is a swap and not a home. Then take
   `TRIAL_PUNCH` out from around it, give it its help cards and manual lines, and add its `punch_test` parts to the ordinary test run.
3. **Neither goes out without** an FM-1 having run the measuring package, a version number of its own, and the owner's word.

The recipes need no promotion: they ship with the website when this is merged. If that is too soon, revert checkpoint 3.

## Where the roadmap stands

| Phase | State |
|---|---|
| 1. What is what, and what it costs | Done: [CONTRACT.md](CONTRACT.md) |
| 2. Places with a character of their own | Three candidates built and measured, none heard. RAINY WINDOW untouched. TOY BOX only tested |
| 3. A sound of your own | Built and tested in a real browser, same place only. A shelf of three sketches nobody has listened to |
| 4. Expressive performance | Two gestures built and tested, none heard. A third was considered and not built. SEL as a modifier: evaluated, not built |
| 5. Hand-over | This folder, one listening page, four experimental packages, one draft pull request |
