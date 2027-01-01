# The candidate: YOUR GROOVE, and the note that hung over MIDI

**Since this page was written** (1 January 2027): the owner answered "Tested: release it". That is all he said: which of the five steps below he went through, and
how each went, is not recorded. On that word both pull requests were merged and the order below was begun, as 1.13.0-beta1. The rest of the page is as it stood
when the candidate was handed over.

**Not a release.** Two draft pull requests, nothing merged, nothing tagged, nothing on an FM-1 from here. This page is what the candidate is, what was checked of
it, the five minutes it needs from its owner, and the order it would go out in once he says so.

What is in it, against 1.12.0-beta1:

1. **A note played while the band naps is let go over MIDI when it is over.** Until now it was held until PLAY was next pressed. Pull request 65, on its own branch
   from main, with its own tests.
2. **PAWS ON has a fourth face, YOUR GROOVE.** Tap a rhythm on the white keys, rest, and whoever has the tune plays it back for eight bars. Pull request 64, which
   has the first change merged into it as it is.

## What the owner has said, and what is not known

He reports that the experiment sounded great to him on the audition page and on an FM-1 (1 January 2027). That is recorded as his report. Not known: which build
and package it was, which FM-1, for how long, how busy the music was, what was plugged in. No blind-test answers were kept, so there is no score. He then asked for
the recommended candidate to be built, one way, the tune: an instruction, not a finding of the blind test.

**What he heard is not this candidate.** He had the experiment, asked for by controller 22. The face, its screen, the Big controls' route and the MIDI fix are
newer than that, and no FM-1 has had them. I have heard none of it.

## How it is played

| To | On the FM-1 | On the Play page's Big controls |
| --- | --- | --- |
| Get there | FX until the screen says YOUR GROOVE: from the room, five presses (SPACE, PAWS ON, IN TIME, THE BAND, YOUR GROOVE). Or hold black key 11 and press FX until it does | "Shape a performance", then "Your rhythm: tap, and the tune answers" |
| Tap | Any white key. Each sounds | The Tap button, or the note keys |
| Be answered | Three taps or more, then leave the last step of the bar free (drawn hollow). The answer starts when the next bar does | The same; the page says whose turn it is |
| Take your turn back | Tap | Tap |
| Leave | HOME. Or FX, on round to the first face; any other page's button; black key 11 let go | Leave, another face, or shutting that part |
| Stop everything | PLAY, as always | Pause |
| Ask what this is | Hold GLO, touch a white key | |

The rest, key by key (GLO, SEQ, ROOM and FINISH, notes and clock from outside, controller 22), is in [CONTRACT.md](CONTRACT.md#the-face-and-everything-else-on-the-instrument).
Nothing that a key did before does something else now, outside the one new face. One thing moved: on PAWS ON, FX goes round four faces and no longer three.

The low pattern's way is not in this build. It is only in the audition build (`python3 tools/groove/audition.py`, `python3 tools/trial/build.py groove`), which says
`groove=2` of itself.

## What was checked, and how

All of it in the simulator, in a made-up browser, or by arithmetic. None of it is a test of an FM-1, a cable, a synth, a phone or an ear.

| Question | Answer | Where |
| --- | --- | --- |
| A key while the band naps; a key and Stop in one block, both ways round; repeats; ten at once; stop and start twenty times; a full output queue; a cable out and in; who owns the clock | Every note-on has its note-off, at the note's own length, without PLAY. 17 of these fail on 1.12.0-beta1. No clock, Start or Stop is sent while it naps, and the music's own time does not move | `tests/stopped_test.c` |
| Did the fix change anything else | Every sample the same in 34 scripts and 51 minutes under two loads. Of some 46,000 MIDI messages, one differs: `80 44 00` on USB at 12,017 ms, when its note was over, and no longer at 12,220 ms, when PLAY was next pressed | `tools/lab/steady.py --let-go`, which refuses any other difference |
| Without the groove (`TRIAL_GROOVE 0`), is it 1.12.0-beta1 | Yes, but for that one note-off. 18 renders the same to the sample | `tests/groove_test.py` |
| With it in and never entered | The same 18 renders, to the sample and the MIDI message. In the whole simulator only the three scripts that go round PAWS ON's faces differ, since there is one more to go round | `tests/groove_test.py` |
| Entered | Answers on the tapped steps, in the key, by whoever has the tune; nobody else changes; given back after eight bars; in all nine places | `tests/groove_test.c` |
| Leaving, by HOME, FX, black key 11 let go, a change of view in the browser; PLAY; an ending; Start and Stop from outside | Off at once. No answer afterwards, no note left on, the white keys are yarn again | `app/tests/groove.txt`, `tests/now_test.mjs`, `tests/easy_test.mjs` |
| Catching the tune (SEQ) while it answers; a save made while it answers, and loaded again | What is caught is the tune as it was. The file is byte for byte the one the tune gives left alone, and nothing of a rhythm comes back | `app/tests/groove.txt`, `tests/groove_test.c` |
| The five things the second reader found in the experiment | Each still has its test, and the face was held to the same: it is not asked for while an ending rings, and a stopped answer is not a caught tune | `tests/groove_test.c`, `app/tests/groove.txt` |
| Is the switch what it says | `TRIAL_GROOVE` is 1 and only 1 in `app/trial.h`; the build says `groove=1` when a computer asks; at 1 the low way cannot be had, whatever is asked | `tests/groove_test.py`, `tests/sound_only_test.py`, `tests/groove_test.c one` |
| Every string fits its place on the screen | Yes | the build's own check, `expect toowide 0` |
| The words file a screen reader fetches | Unchanged: the same file, and no old one was touched | `tests/site_test.py` |

External clock, Start, Stop and a change of who leads were driven by made-up MIDI bytes in the simulator and in `tests/stopped_test.c`. Nothing was plugged in.

## The packages

GitHub builds them for every push of pull request 64, from one commit and one configuration, and they are not signed:

| Artifact of the run | File | What it is |
| --- | --- | --- |
| `zoomies-fm1-test-build` | `zoomies.fwsc` | The candidate: the ordinary build. Asked by a computer it says `sound=1;groove=1;` |
| `zoomies-fm1-measuring-builds` | `zoomies-measuring.fwsc` and two more | The same source, timing itself. They say `build=measuring` and the commit. For an evening with a cable, never for playing |
| `zoomies-fm1-EXPERIMENT-borrow-my-groove` | `zoomies-trial-groove.fwsc`, its measuring twin | Not the candidate: the audition's build, with the low pattern's way as well. It says `groove=2` |

Which commit, which run, the sizes, the memory and the SHA-256 of each are in pull request 64's description, written from the run of its last commit, so that
this page never has to change after the packages are built. A package from an earlier commit, or the one the owner had the experiment on, is not this one.

## Known limits

- **A cable pulled out cannot be helped.** The note-off is sent when the note is over; if nothing is connected then, the other end never gets it
- **The answer needs a free last step.** Tap on the last sixteenth of a bar and the turn stays yours for another bar. The screen says so, but it is the one thing to learn
- **Off the face, the FM-1's screen does not show a groove asked for by controller 22.** Big controls do. On the instrument itself it can only be on while its face is up
- **If whoever has the tune is in bed, nobody answers.** The screen says who and why
- **Nothing is kept.** No way to hold on to a rhythm was built
- Eight bars, three taps, ten taps a bar before thinning: unchanged from the experiment, and chosen without ears
- Not tried by anybody: the face on an FM-1, a real phone, a screen reader, Safari or Firefox, somebody who has never played Zoomies

## Five minutes, for the owner

With the candidate's package on the FM-1 (and its measuring twin for step 5, if there is time). Each is a, b or c: **a** as written, **b** not quite (say what), **c** no.

1. **Enter and be answered.** FX until the screen says YOUR GROOVE. Tap three or more on one white key, and stop. Does whoever has the tune play your rhythm from the next bar, and does the screen say who?
2. **Interrupt and leave.** Tap while it answers: is it your turn at once? Press HOME, and play a few white keys: are they ordinary yarn, and does no answer come afterwards?
3. **Stop, finish and catch.** Back on the face, while it answers: PLAY, then PLAY again. Then, answering again, SEQ to catch and SEQ to let go, and SAVE to a spare box. Then FX three times to THE BAND and white key 13 for a finish. Any note left hanging? Anything of your rhythm in what was caught, saved, or in the finish? Does PLAY after each start clean?
4. **The hanging note.** With a synth or a MIDI monitor on USB or the jack: while the band naps, play white keys. Then PLAY and stop quickly a few times with keys going down. Does every note end by itself, without another PLAY?
5. **Busy.** In LASER POINTER with ZOOMIES all the way up, tap fast for a minute. Clicks, a stumble, a late screen? With the measuring package, its readings say the rest; without it, this stays open.

## The version, and the order

Next unused number: **1.13.0-beta1**. There is no such tag or release; 1.12.0-beta1 is the newest. A new face is a new feature, so the middle number goes up.
If only the MIDI fix were to go out, it would be 1.12.1-beta1.

Nothing below is done until the owner says so.

1. Pull request 65 out of draft and merged into main. (The website is rebuilt, and is the same: it is firmware only.)
2. Pull request 64 out of draft and merged into main. **This puts the fourth face on the website's Play page at once,** since the browser's Zoomies is built from
   main, while the installer still offers 1.12.0-beta1. That has been the way with every feature so far.
3. `docs/RELEASE-NOTES.md` brought up to 1.13.0-beta1 (a draft of what is new is below), merged, green.
4. `git tag v1.13.0-beta1` on that commit, pushed. GitHub builds, signs and leaves a draft release.
5. The draft's `.fwsc` on his FM-1, and the five minutes above with that file. It is not the same file as the test build.
6. The draft published; then `release` and `release_sha256` in `site/site.toml`, README's "Where it stands", merged: the installer offers it.

Taking it back: [PUBLISHING.md](../PUBLISHING.md#taking-it-back).

### What the release page would say is new

**Tap a rhythm, and the tune plays it back.** Press FX five times: SPACE, PAWS ON, IN TIME, THE BAND, and now YOUR GROOVE. There every white key is a tap. You
don't need a tune: one key will do.

- **Tap three times or more, then rest.** Leave the very end of the bar free: the screen shows the bar, and the step to leave. When the next bar begins, whoever has the tune plays its own notes on your taps, for eight bars
- **Tap again and it's your turn.** HOME leaves, and the white keys are yarn again
- **Nothing of it is kept:** not in a box, a link, undo or a caught tune
- **One thing moved:** on PAWS ON, FX now goes round four faces

**Fixed: a note that hung over MIDI.** A key played while the band napped stayed on at a synth until PLAY was pressed again. Now it ends when it is over.
