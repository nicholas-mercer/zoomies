# What the roadmap rests on

31 December 2026, `main` at `a05e109`. Four kinds of evidence, kept apart: **played** (somebody did it on the real thing), **tested** (simulator or host, by a script), **measured** (this round, below; also not an FM-1), **guess**. A test says it does what we meant. It doesn't say anybody understood it.

- [What's there](#whats-there)
- [Where it's likely to go wrong](#where-its-likely-to-go-wrong)
- [Measured in this round](#measured-in-this-round)
- [What it stands on](#what-it-stands-on)
- [Getting the sound out](#getting-the-sound-out)

## What's there

| | State | On an FM-1 | By somebody new |
| --- | --- | --- | --- |
| Yarn, Pancake's answer, a phrase learned the second time (`throw`, `answer`, `learn`, `app/music/music.c:1193` to `1318`) | Released, tested | Played since 1.4.0-beta1; not looked at one by one | Never |
| Each pet's TANGLE and LEASH, bed | Released, tested | The same | Never |
| SEQ to catch, and up to three rounds back (`catch_it`, `catch_earlier`, `app/app.c:1000`, `1029`) | Released, tested | The same | Never |
| Sixteen boxes; one that can't be read says so (1.7.2) | Released, tested | "Working on device", no details | Never |
| HOME: takes out, puts back, undoes one big change, clean slate (`undo`, `app/app.c:859`) | Released, tested, hardened in 1.7.2 | The same | Never |
| PAWS ON (1.7), PULSE and SWELL (1.8.0) | Released, tested | PAWS ON: only within that same report. **PULSE and SWELL: no result** | Never. Not compared by ear either |
| Links, files, a zip of all boxes | Released, tested | Five-minute check not reported | Never |
| Workbench, one pet to another synth, MIDI file (1.8.1) | Released, tested with made-up ports | "Works fine" for the Workbench (1.6.2). **No real synth or DAW** | For the owner and other makers, not beginners |
| Undo for SEQ, one TANGLE for all, notes turned away | [Proposed](../playing-clarity/PROPOSALS.md), undecided | | |
| A sound file, an ending, other people's creations on the site | Not there | | |

**Not merged:** only [PR 9](https://github.com/nicholas-mercer/zoomies/pull/9), "the next ten", from 29 December. Most of it has been built since, or overtaken. Nothing here depends on it.

**Never done:** no first turn by anyone has been watched and written down. The [FM-1 list](../acceptance/README.md) has no result. One [measuring session](../performance/README.md) has been, on a test build of 1.6.0, in three of nine places.

## Where it's likely to go wrong

| | What | Kind | Where |
| --- | --- | --- | --- |
| Start | Knobs, buttons and 27 keys, already playing. Which first? | Guess | [WATCHING](../beta/WATCHING.md), part one |
| **Contribute** | **Your note's first return is missing in 72 of 100 presses** | **Measured** | `music.c:1222`, `:1347` |
| Contribute | A return sounds like the tune. Only rings on the screen tell them apart | Code, measured; whether ears manage is a guess | `yarn()`, `music.c:1325` |
| Understand | Some knobs do next to nothing in some places | Measured for [three](../sonic-character/SOUND.md); others only suspected | below |
| Explore | A knob, SEQ and bed aren't taken back by HOME | Tested, and written in the release notes | `turn()`, `app.c:539`; `call()`, `:658` |
| Explore | Two versions can be compared with a box and HOME. Nothing says so | Measured | below |
| Perform | PLAY stops all of it in an instant. There is no ending | Code | `CMD_PLAY`, `play.h:303` |
| **Keep** | Loose yarn isn't in a box, and the manual says both that it is (line 34) and that it isn't (164) | Code | `music.h`, above `phrase_t` |
| Keep | A box keeps notes you put in a caught tune, but no longer knows they were yours: no rings, and HOME can't take them out | Code; that it matters is a guess | `music.h`, above `put_t` |
| Return, share | What you made can be heard only inside Zoomies | Code | `site/pages/play.html` |

## The five outcomes

| | Best thing there already | What's missing | Next slice |
| --- | --- | --- | --- |
| My part is audible | Yarn, the answer, learning | A dependable return, and one you can hear is yours | Step 1 |
| I can explore and get back | HOME, boxes, SEQ held back in time | Knobs, SEQ and bed; and knowing that comparing works | Words, then step 3 |
| I can perform a little journey | ALGORITHM, bed, SEQ, PAWS ON, REC | An ending | Play it first; step 4 |
| Touching a control teaches me | GLO, "Now: ..." for resting pets, "too calm", ECHO at nothing (`note_of`, `app.c:1194`) | Knobs with dead ends, by place | Step 5 |
| I leave with something | Links, files, boxes, MIDI | Sound. Four creations of ours show how a shelf would work | Step 2 |

## Measured in this round

On a Mac, with the instrument's own C, or its browser build. **Nothing here is an FM-1 or a person.**

- **Returns.** 1,800 single notes, nine places, 200 seeds each, at random moments. The table is in [the first brief](1-HEAR-THAT-ITS-YOURS.md#what-is-wrong). A one-line mending, on a copy: first return from 0 to 97 in 100 for the late presses. `music_test` and `save_test` passed unedited with it.
- **Phrases of four.** Two bars on, your own came back whole 18 times in 100, partly 27, not at all 54. Pancake answered 1,609 of 1,800; 87 in 100 of the answers' notes were heard as his.
- **How crowded it is.** 14 to 22 other high notes in the two bars round a return, but 4 in UNDER THE SOFA. Returns and tune are both at about 84 of 127.
- **The press itself is heard.** It changes the mix by 1 to 4 dB in the quarter second after it, in eight of nine places. In 3 AM about -1, and once -11: loud chords there may hide it. Three seeds and four keys, so a hint only.
- **Comparing.** Pack A, change the knobs, open A: HOME, held, goes to the changed one, and again to A, and so on. The sound's numbers changed places each time.
- **A knob alone:** HOME left it as it was.
- **Knobs.** One seed, eight seconds, the long-term spectrum of each half. WIDE's upper half moved it by 0.5 dB at most, CHONK's little, METAL's lower half in TOY BOX 0.0. This can't see width or movement, which is what WIDE is for. A list to listen to, not a verdict.
- **A session played again.** 60 seconds, 309 keys and knobs, from the browser's own log: none of 2,646,016 samples different.
- `lab.py full`: nothing wrong that it looks for.

## What it stands on

Three answers only: fine as it is, a small thing for a named step, or later.

| | | Why, and what it would cost to keep |
| --- | --- | --- |
| Who owns which state: music, sound, passing gestures, screen, saves | **Fine** | The interrupt owns the music and the screen sees a copy; requests go through a queue; `phrase_t` is all that is saved; PAWS ON leans on the knobs and never writes them. [ARCHITECTURE](../ARCHITECTURE.md) |
| The same every time | **Fine** | Luck comes from the seed, bar and step. Two things aren't in a creation: when you pressed, and the guard that drops notes above 88% load (`app/load.h`). So a creation is not a recording |
| Yarn's "just thrown" | **Small, step 1** | One number means both "how long yet" and "just thrown". A mark of its own. Not saved, so nothing to keep up |
| Who owns a press, and how it ends | **Fine** | HOME does what it said or nothing (`tests/accept_test.py`) |
| What undo covers | **Small, step 3, if it goes ahead** | A knob has to become a step without every click being one. Write the rule down before the code: it is a promise for good |
| Formats, versions, backups | **Fine; one thing wanted upstream** | Older saves open, newer ones are locked. The boxes fill 3,832 of 3,840 bytes, so **there's no room for one more field**: any idea that needs one needs a new layout. fm1-base can't tell absent from damaged or older |
| Time, load, memory, queues | **Fine for 1 and 2; not known everywhere** | Fixed numbers of voices, notes and requests; two cores share the voices. RUST CLAWS was at 78%, 3 AM and BIG ROOM 59%. Late blocks came only with saves. Six places never measured. Steps 1 and 2 add nothing to an FM-1's load; anything that adds sound needs [a measurement](../implementation/FM1-MEASURING.md) first |
| One set of rules for browser, FM-1, Workbench, command line | **Fine** | The same C and the same USB messages, held to by `contract_test.c` and `play_test.mjs` |
| An app's own part of the browser page | **Small, step 2** | fm1-base has the place for it; Zoomies hasn't used it. Two small files and their tests. The cost: looked at whenever fm1-base's page moves on |
| Tests, listening, hardware | **Fine; two to use more** | Event and sample checks are strong. Blind listening has pages, and one of them was never used. The FM-1 list ties a result to a version, and has none |
| Adding a place, a knob or a gesture | **Later** | The tables say how already (`app/vibes.h`, `app/music/worlds.h`, `app/sound/params.h`, `app/sound/timed.h`). Write the recipe while making the next one, from what was really needed |
| A rewrite, plug-ins, effects loaded while playing, a matrix of modulations, a new save format | **Later, or never** | Nothing in the five steps needs one. Each would have to be kept up by one person, and tested against two chips and a browser |

## Getting the sound out

Read on [MDN](https://developer.mozilla.org/en-US/docs/Web/API) on 31 December 2026. Only to say what could be done.

| | Keeps | Leaves out | Needs |
| --- | --- | --- | --- |
| **Listening to the page's own sound** (step 2) | What was heard: timing, MIDI notes, opened creations | What came before it was listening | A second audio node. No permission. Memory: about 10.6 MB a minute at 44,100, more while saving |
| Playing the session again | The same, sample for sample before it is made into a file, very fast | MIDI notes, opened creations, boxes from before: the log hasn't got them | More in the log, and that log is fm1-base's |
| Rendering a creation afresh | A clean version of any length | **Your performance.** It's another one, by the same pets | No permission. A length to choose |
| [MediaRecorder](https://developer.mozilla.org/en-US/docs/Web/API/MediaRecorder) | What was heard | Exactness: the format is the browser's choice, and MDN promises none | Little code |
| An FM-1 over USB, any recorder | What came out, at MASTER | The computer's own sound | A recorder. **Untried with Zoomies** |
| The same, in the browser | The same | Perhaps some of it: browsers clean up microphones unless told [not to](https://developer.mozilla.org/en-US/docs/Web/API/MediaTrackConstraints) | [The microphone permission](https://developer.mozilla.org/en-US/docs/Web/API/MediaDevices/getUserMedia), asked for by the browser, and picking the right input |

A creation is the instrument and where it had got to. A recording is one time it was played. A shelf shows creations; whether somebody's recording may be shown is a separate yes.

## What code can decide, and what it can't

| From code and tests | Only by playing or watching |
| --- | --- |
| That the return is missing, and mended | Whether it's heard as yours, and which of the two ways is nicer |
| That a sound file is the sound, turned into 16 bits as written down | Whether anybody wants one, and tells it from a link |
| What HOME can take back | Whether people are afraid, and what they reach for |
| That an ending lands on the beat | Whether it feels like one |
| How much a knob changes | Whether it can be heard, and whether it matters |
| Notes and messages out of USB | What a real synth, DAW or FM-1 makes of them |
