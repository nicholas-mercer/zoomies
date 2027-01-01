# Borrow my groove

**In the ordinary build from 1.13.0-beta1 on,** on its owner's word that he tested the candidate (without details). It began as an experiment, and this page is the experiment's record. Since then: `app/trial.h` has
`TRIAL_GROOVE 1`, PAWS ON has a fourth face, YOUR GROOVE, and the tune answers. What the candidate is, how to try it in five minutes, and the order it would go out
in: [CANDIDATE.md](CANDIDATE.md). At 0 not a line of it is compiled, and `tests/groove_test.py` holds that build against 1.12.0-beta1: every sample, and every MIDI
message but one note-off that is no longer late.

The owner reports that the experiment sounded great to him on the audition page and on an FM-1 (1 January 2027). That is his report, and all of it: which build it was, which FM-1, for how long, how busy the music was and what was plugged in are not known, and no blind-test score was kept. It was the experiment as it then was, asked for by controller 22, before the face below existed. I have not heard any of it.

Below, "the experiment" is what was built first: two ways, asked for only by controller 22. The second way (the low pattern answers) is still in the audition build
and nowhere else.

The idea it tries: *I tap a rhythm. The pets make something of it. I can hear that it came from me.* One key is enough. No melody is needed.

What it is, in one paragraph: while it is asked for, a white key sounds once and is written down only as a step of the bar. When you leave the end of a bar free, one pet
(whoever has the low pattern, or whoever has the tune: you choose) plays **its own notes on your steps** for eight bars, and then has its own pattern back. A tap during
the answer stops it. Leaving, PLAY, another tune or a Start from outside leave nothing of it behind, and nothing of it is ever in a save.
Every rule is in [CONTRACT.md](CONTRACT.md).

## What the instrument does with a tapped rhythm today

Measured on 1.12.0-beta1's engine (`python3 tools/groove/baseline.py`, and the first table below), three places, seeds nobody chose by ear:

- **The key bounces.** Six taps on one key become 9 to 13 more notes in the next two bars, and the yarn goes on sounding for eight bars. Two bars on, what sounds is
  only about half alike to what was tapped (0.50 to 0.64, where 1 is the same steps).
- **Pancake answers late and in part.** His first note is 8 to 24 steps after your last tap, and his answer has 17 to 64% of the steps you tapped. He keeps the last
  eight notes he heard, so of a burst he says back the end.
- **Thinking costs you the answer.** A pause of half a bar in the middle of a rhythm, and nothing is said back at all (0 of 15). Two taps: never.
- **No pet's own playing changes.** In no run did a pattern or a pet's notes change, with one exception that needs a melody: three or more different keys played twice
  become the tune (9 of 9), and the bass follows. One key is never learned, by design.

So today a rhythm without a melody is echoed by the ball of yarn and partly by Pancake, and is never taken up by the band. That is the gap this tries.

## What was read first

Six sources, all read in full by one helper on a smaller model (see "Who did what"), none of them about Zoomies, and none with a number that can be borrowed unheard.

| Source | What it says that bears on this | Its limits |
| --- | --- | --- |
| Pachet, *The Continuator: Musical Interaction with Style*, 2003/2004 ([paper](https://www.francoispachet.fr/wp-content/uploads/2021/01/pachet-03g.pdf)) | A reply that keeps the player's tempo and metre; the end of a phrase found from the player's own gaps, not a fixed time; **new input stops the reply at once** | Pitched phrases from pianists; its numbers are for a keyboard and a Markov model, neither of which is here |
| Weinberg and others, *Shimon*, NIME 2009 ([paper](https://www.nime.org/proceedings/2009/nime2009_070.pdf)) | Silence read as permission to play; replies placed on multiples of the beat; play less when the other plays more | A marimba robot with trained jazz players; nothing measured with beginners |
| Hansen and others, NIME 2012 ([paper](https://www.nime.org/proceedings/2012/nime2012_123.pdf)) | For novices a turn is a whole phrase, and they notice when a gap is filled for them | A small study; a different instrument |
| Magenta, *A.I. Duet*, 2017 ([post](https://magenta.withgoogle.com/2017/02/16/ai-duet)) | The length of the pause before the reply matters to whether it feels like a reply | A blog post: no numbers, and a neural model this does not use |
| Erdem and Griwodz, *dB: drummer bot for finger-tapping*, NIME 2024 ([paper](https://nime.org/proceedings/2024/nime2024_12.pdf)) | A tapped one-line rhythm as the whole input; players reported **weak ownership** of what came back when it was transformed far | A generative drummer; drums are out of scope here. Its warning is the useful part |
| David and others, PLoS ONE 2016 ([paper](https://journals.plos.org/plosone/article?id=10.1371/journal.pone.0161156)) | The feeling of having caused a sound falls as the sound is delayed after the tap | A laboratory tapping task, not music |

Not obtained: Knoblich and Repp 2009 (on recognising one's own tapping), so nothing here leans on it.

What was taken from them, as design and not as proof: the tap sounds at once (David); the turn ends on the player's own rest at a musical boundary, never a timer
(Pachet, Weinberg, Hansen); the reply keeps the metre and begins on a bar line (Pachet, Weinberg); a tap stops the reply (Pachet); and the reply keeps the rhythm exactly
and changes only the notes, because the one study with a tapped line found that far transformations were not felt as one's own (Erdem). **No source says what pause is
right or what makes a reply sound "mine".** Those are the listening questions below.

## The two ways, and the hypotheses

At most two were allowed, and there are two. They share everything but who answers.

| | Way 1: the low one | Way 2: the tune |
| --- | --- | --- |
| Who | whoever has the low pattern (G in most places) | whoever has the tune (Pancake in most places) |
| Notes | the chord's root where you lean (your first tap, and taps on a beat); what its own pattern has on that step elsewhere | the note the tune is on by then, over the chord as it is |
| Kept | your steps, exactly; over one bar or two | the same |
| Changed | which notes, how long, who plays | the same |

**It would be a success if**, blind, a listener picks the tapped rhythm out of three for the experiment's clips clearly more often than one in three and more often
than for today's; says it feels like an answer; and does not say it crowds the band.
**It has failed if** they pick no better than for today's instrument, or pick the shuffled rhythm as readily as their own, or say the band is too busy, or the
one-key tapper does not say without being asked that somebody took it up.

## What the numbers say

`python3 tools/groove/evaluate.py`: eight original rhythms (`tools/groove/common.py`; none is from a tune, a player or a collection), seeds 52001 to 52005, which were
not looked at while any of this was written, in LASER POINTER (rhythmic), RAINY WINDOW (sparse) and UNDER THE SOFA (led by the bass). A tap is put a little off the grid,
as a hand would. Every row is all 15 runs. Nothing here was listened to: these count MIDI notes.


**The instrument as it is (15 runs a row: 5 seeds, 3 places)**

| tapped | taps | Pancake answered | his first note, steps after the last tap | share of the tapped steps in his answer | bounces in the two bars after | the yarn two bars on, alike to the taps (1 the same) | bars until nothing of it is heard | became the tune | runs in which a pet's own note changed |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| one key, six taps | 6 | 15/15 | 15..24 | 0.17 | 10..13 | 0.64 | 8.0 | 0 | 0 |
| one key, with a breath | 6 | 15/15 | 17..19 | 0.31 | 9..12 | 0.50 | 7.9..8.0 | 0 | 0 |
| one key, then thinking | 6 | 0/15 | - | 0.00 | 8..11 | 0.50 | 7.9..8.0 | 0 | 0 |
| one key, on and off the beat | 6 | 15/15 | 14..15 | 0.32 | 10..13 | 0.52 | 7.9..8.0 | 0 | 0 |
| sparse, three taps | 3 | 15/15 | 8..14 | 0.64 | 9..11 | 0.55 | 7.6..8.0 | 0 | 0 |
| very sparse, two taps | 2 | 0/15 | - | 0.00 | 8..9 | 0.93 | 8.0 | 0 | 0 |
| a burst, all over the keys | 14 | 15/15 | 13 | 0.42 | 19..21 | 0.63 | 8.0 | 0 | 0 |
| a little tune | 5 | 15/15 | 11 | 0.39 | 17..19 | 0.53 | 8.0 | 0 | 0 |

**The experiment, way 1: the low pattern answers**

| tapped | taps | answered | first note, steps after the last tap | bars long | share of the tapped steps it plays | notes a bar on steps nobody tapped | alike to what that pet would have played | its notes a bar (its own pattern's) | the whole band's notes a bar (untouched) | the same every bar | the untouched band again afterwards | runs in which another pet changed |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| one key, six taps | 6 | 15/15 | 2 | 1 | 1.00 | 0.00 | 0.18 | 6.0 (2.5) | 18.4 (14.9) | 15/15 | 15/15 | 0 |
| one key, with a breath | 6 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.18 | 6.0 (2.5) | 18.4 (14.9) | 15/15 | 15/15 | 0 |
| one key, then thinking | 6 | 15/15 | 16 | 2 | 1.00 | 0.00 | 0.22 | 3.0 (2.5) | 15.4 (14.9) | 15/15 | 15/15 | 0 |
| one key, on and off the beat | 6 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.20 | 6.0 (2.5) | 18.4 (14.9) | 15/15 | 15/15 | 0 |
| sparse, three taps | 3 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.26 | 3.0 (2.5) | 15.4 (14.9) | 15/15 | 15/15 | 0 |
| very sparse, two taps | 2 | 0/15 | - | - | - | - | - | - | - | - | - | 0 |
| a burst, all over the keys | 14 | 15/15 | 3 | 1 | 0.50 | 0.00 | 0.19 | 7.0 (2.5) | 19.4 (14.9) | 15/15 | 15/15 | 0 |
| a little tune | 5 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.24 | 5.0 (2.5) | 17.4 (14.9) | 15/15 | 15/15 | 0 |

**The experiment, way 2: the tune answers**

| tapped | taps | answered | first note, steps after the last tap | bars long | share of the tapped steps it plays | notes a bar on steps nobody tapped | alike to what that pet would have played | its notes a bar (its own pattern's) | the whole band's notes a bar (untouched) | the same every bar | the untouched band again afterwards | runs in which another pet changed |
| --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- | --- |
| one key, six taps | 6 | 15/15 | 2 | 1 | 1.00 | 0.00 | 0.27 | 6.0 (4.8) | 16.0 (14.9) | 15/15 | 15/15 | 0 |
| one key, with a breath | 6 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.21 | 6.0 (4.8) | 16.0 (14.9) | 15/15 | 15/15 | 0 |
| one key, then thinking | 6 | 15/15 | 16 | 2 | 1.00 | 0.00 | 0.24 | 3.0 (4.7) | 13.1 (14.9) | 15/15 | 15/15 | 0 |
| one key, on and off the beat | 6 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.28 | 6.0 (4.8) | 16.0 (14.9) | 15/15 | 15/15 | 0 |
| sparse, three taps | 3 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.27 | 3.0 (4.8) | 13.0 (14.9) | 15/15 | 15/15 | 0 |
| very sparse, two taps | 2 | 0/15 | - | - | - | - | - | - | - | - | - | 0 |
| a burst, all over the keys | 14 | 15/15 | 3 | 1 | 0.50 | 0.00 | 0.32 | 7.0 (4.8) | 17.0 (14.9) | 15/15 | 15/15 | 0 |
| a little tune | 5 | 15/15 | 4 | 1 | 1.00 | 0.00 | 0.30 | 5.0 (4.8) | 15.0 (14.9) | 15/15 | 15/15 | 0 |

**The control: the same hand, a shuffled rhythm. How alike the answer is to the rhythm it is held against (1 the same steps, 0 none in common)**

| way | rhythm | its steps | the shuffled one's | answer to it | answer to the shuffled one | runs in which the true one is more alike | today's yarn, two bars on |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 1 | one key, six taps | [0, 3, 5, 8, 11, 14] | [0, 2, 7, 10, 13, 14] | 1.00 | 0.20 | 15/15 | 0.64 |
| 1 | one key, with a breath | [0, 2, 3, 9, 11, 12] | [0, 4, 5, 7, 8, 12] | 1.00 | 0.20 | 15/15 | 0.50 |
| 1 | one key, on and off the beat | [0, 4, 6, 7, 10, 12] | [0, 1, 2, 3, 5, 12] | 1.00 | 0.20 | 15/15 | 0.52 |
| 2 | one key, six taps | [0, 3, 5, 8, 11, 14] | [0, 2, 7, 10, 13, 14] | 1.00 | 0.20 | 15/15 | 0.64 |
| 2 | one key, with a breath | [0, 2, 3, 9, 11, 12] | [0, 4, 5, 7, 8, 12] | 1.00 | 0.20 | 15/15 | 0.50 |
| 2 | one key, on and off the beat | [0, 4, 6, 7, 10, 12] | [0, 1, 2, 3, 5, 12] | 1.00 | 0.20 | 15/15 | 0.52 |

**A tap a beat and a half into the answer**

| way | notes of the answer after it, before the next bar line | steps until it answers again (with that tap added) |
| --- | --- | --- |
| 1 | 0 | 10 |
| 2 | 0 | 10 |

**Room in the queues (music.h: 16 events a tick, 24 notes waiting)**

|  | the most in one tick | the most waiting at once |
| --- | --- | --- |
| untouched | 7 | 8 |
| today, tapped | 8 | 8 |
| the experiment, tapped | 8 | 8 |

**What they do and do not show.**

- Latency: the answer's first note is 2 to 4 steps after the last tap for a rhythm of one bar (today: 8 to 24), and 16 for one with a bar's thinking in it, which today
  gets no answer. It is never sooner than two steps, because a free last sixteenth is what ends the turn.
- Kept and changed: every tapped step is played and no other, the same in every bar, except a wall of taps (14 in a bar), which is thinned to half.
- Density: **way 1 makes the band busier.** The low pattern goes from 2.5 notes a bar to 6 for a six-tap rhythm, the band from 14.9 to 18.4. Way 2 adds about one
  note a bar, and a sparse rhythm makes the band sparser (13.0). Whether 18 crowds a place is a listening question, and the likeliest reason to drop way 1.
- Stability: after the eight bars the band is note for note what it would have been, 15 of 15, and no other pet changed in any run.
- Interrupt: a tap a beat and a half into an answer, and not one more note of it is played.
- Capacity: the most events in a tick and the most notes waiting are what they are today (8 and 8, of 16 and 24). The six notes the load guard protects are untouched.
- **The control proves less than it looks.** The answer is alike to the true rhythm at 1.00 and to the shuffled one at 0.20 because the engine copies the steps. It
  shows the engine answers the rhythm it was given and not the number of taps. It does not show anybody can hear that. Only the blind clips can.

## Playing it

```bash
python3 tools/groove/audition.py
```

and open http://127.0.0.1:8378/ (this computer only; Ctrl-C shuts it). It needs what `tests/run_site.sh` needs (`base/tools/setup_toolchain.sh --only zig,fm1-reader`).
The page is the browser's Zoomies built with the experiment in it, through the one bridge every page uses, with a banner saying what it is. Beside it: who answers, a
TAP pad (Space does the same, and so do the instrument's own white keys), Leave, and whose turn it is, in words. It is never put up: Vercel does not build it, and the
ordinary Play page and Big controls are not touched.

### Ten minutes, the first five with one key

The page has these as a list to tick, with a box for notes.

1. Switch on and listen for eight bars. Do nothing.
2. Press **The low one**. Tap a short rhythm on the pad, then stop. Did somebody take it up? Who?
3. Let the eight bars run out. Did you notice it being given back?
4. Tap another rhythm, and tap once more in the middle of the answer. Did it get out of your way?
5. Tap half a rhythm, wait a bar while you think, tap the other half. What did it make of that?
6. Press **The tune** and tap the same rhythm. Which of the two sounds more like yours?
7. Send the low pet to bed, press **The low one** and tap. Nothing should answer. Is that clear from the panel?
8. Mash the keys for a bar. Is what comes back a mess?
9. Press **Leave** in the middle of an answer. Is the band what it was?
10. Press PLAY in the middle of an answer, and PLAY again. Nothing of the rhythm should be left.

**Somebody who has never played it**, if there is such a person: say only "tap something on this one button and stop", and watch. Whether they say, unasked, that
somebody copied them is the result.

### Fifteen to twenty minutes, blind

The same page, part 3. 44 clips rendered from seed 53001 on (the next seeds after the evaluation's, taken in order, none left out), with names that say nothing; which
is which is in `key/key.json` beside the page, shown only by **Show which was which**. Every clip is as the instrument made it. A tick box plays the clips of one
question at the same loudness, by one number for the whole clip.

- **A. Which rhythm did this come from?** Nine clips: three places, and in each today's instrument, way 1 and way 2, in an order you are not told. For each, three
  tapped rhythms to hear first, all of six taps, and you choose one.
- **B. True or shuffled?** Six: the experiment answering a rhythm, and answering the same taps shuffled. You hear the rhythm; which clip came from it?
- **C. How does it feel?** Six: does it feel like an answer, does it leave room, would you want to go on.
- **D. A two-way session,** about a minute in each place: taps, an answer, a tap over it, another rhythm, and being given back. Today's beside the experiment's.

**Save my answers** writes a file on your computer and nowhere else: your answers, and beside each what it was. Nothing is sent anywhere, and the page keeps nothing
of what you tap.

## What it costs

| | |
| --- | --- |
| RAM | 28 bytes in `music_t` (`groove_t`), which the instrument has twice: 56. On an FM-1, from CI's build of f2617b6: 76 bytes, 51,340 of 98,304 against the ordinary build's 51,264. Code kept in RAM is the same (3,668 bytes), and so is the pool (264,460 of 344,064) |
| Flash | 2,908 bytes, from the same build: an image of 254,664 against 251,756. The package file is the same size either way (616,895 bytes), as it is padded |
| In a save, a box, undo, a shared link | nothing. `phrase_t` is 220 bytes with or without it, and no format has a new version |
| A tick of the music | on this Mac, 15.9 ns without taps and 16.3 ns with a rhythm being answered (`groove_test cost`). That says nothing about an FM-1 |
| The most work in one step | one more note than the pattern it replaces would have asked for, at most; at a bar line, three loops of 32 or fewer. Nothing is searched, allocated or waited for |
| Notes at once | no more than today: the most waiting is 8 of 24 in every run, tapped or not |
| Flash writes | none |

## The FM-1 packages

CI builds two for this branch, as the artifact `zoomies-fm1-EXPERIMENT-borrow-my-groove`: `zoomies-trial-groove.fwsc` and the same timing itself,
`zoomies-trial-groove-measuring.fwsc`. Each says `TRIAL groove` and `groove=1` and its commit when a computer asks, and `PACKAGES.json` beside them has their sizes and
SHA-256. They say `groove=2` now: the audition's build, with both ways by controller 22 (0 leave, 1, 2) and the face as well. **Neither is a release.** The owner
reports having had the experiment on an FM-1; which package that was is not recorded, and the ones CI builds from a newer commit have been on none.

**The mapping is built:** PAWS ON's fourth face, in the ordinary build, with the tune's way only. [CONTRACT.md](CONTRACT.md) has what every key does there, and
[CANDIDATE.md](CANDIDATE.md) what was checked of it. Nobody has seen it on the hardware yet, and no beginner has tried it.

## Checkpoints

Each builds and passes its own tests alone.

| | What | Needs | To take it out |
| --- | --- | --- | --- |
| 1 | The engine behind `TRIAL_GROOVE`, controller 22, the engine's tests, and the test that the ordinary build is 1.12.0-beta1 | `TRIAL_PERFORM` (already 1) | Revert alone |
| 2 | The evaluation, the audition page and its blind clips, the page's test, CI for both and for the experimental packages | 1 | Revert alone: 1 stays, unplayable but tested |
| 3 | These two documents | 1 and 2 | Revert alone |
| 4 | What an independent reading found, put right, each with its test; the costs as CI reports them | 1 to 3 | Revert alone: the five defects come back |

## What was checked, and what was not

Checked here: the engine in all nine places against every MIDI message it sends, and each rule of the contract (`tests/groove_test.c`); the ordinary build against
1.12.0-beta1, every sample and log of 18 renders; the experiment built in and never asked for, the same; both under load (`tools/lab/steady.py`, 33 scripts, 50
minutes, 45,486 MIDI messages, all the same); the page in Chrome with a mouse, with keys and with a made-up finger (`tests/groove_test.mjs`, 19 checks); `tests/run_tests.sh`
and `tests/run_site.sh` whole.

Not checked by me: **how any of it sounds.** I cannot listen, and did not; the owner has, and his report is at the top. Not checked by anybody, as far as is
recorded: the face on an FM-1, a real phone, a screen reader, Safari or Firefox, somebody who has never played Zoomies. Whether eight bars, one free sixteenth or three taps are the right numbers: each is a guess with a reason, in `app/music/music.h`.

## Found on the way, in the ordinary instrument

A white key pressed while the band naps (or in the same moment as PLAY stops it) leaves its note on over USB MIDI until PLAY is pressed again: the notes waiting to be
let go are only looked at while it plays. It is in 1.12.0-beta1 and it is not the experiment's. A synth on the other end would hold that note. **Fixed since,** in
its own change (pull request 65, `tests/stopped_test.c`), which the candidate has in it.

## Who did what

Written in one session by Claude (Fable 5.2). Two helpers were allowed, one at a time. One was used: a single general-purpose helper on a smaller Claude model
(Sonnet) read the six sources and reported on them; it wrote no code. The second, the same kind, read the engine, the contract and the tests without having written
them, and changed nothing. It found five things that were wrong, all since put right and each now with a test that fails without the fix: the experiment could be
asked for while an ending rang and was still there after it; a time round with a stopped answer in it could be caught as the tune; three taps could fold into two
and go unanswered; and the contract said more than the engine did about the rest before a bar line and about way 1 where the bass leads. It also listed what the
test takes on trust, which the contract now says. No other model, generator, paid
service, dataset or weights. How much of the usage allowance this took is not shown to me, so I cannot say.

## What I would do with it

**Refine one point, then decide by ear: keep way 2 as the candidate, and listen to way 1 only for whether it crowds.** The reasons that need no ears: both ways answer
every rhythm of three taps or more within a beat, exactly, and leave nothing behind; way 2 does it without making the band busier. The reason to hold back: "I can
hear that it came from me" is the whole point, and nothing here has been heard. If part A of the blind test is no better for the experiment than for today's
instrument, keep neither.

## Left for the owner to decide

*As it stood when the experiment was handed over. Since then the owner asked for the recommended candidate to be built: one way, the tune, on a face of PAWS ON.
That was an instruction to build it, not a blind-test result. Points 3 and 4 are still open, and 5 is done.*

1. Keep neither, refine, or go on to a mapping on the FM-1. (a/b/c, after the ten minutes and the blind page.)
2. One way or two. My guess is one, the tune.
3. **Keeping a rhythm.** Not built. Today the answer is given back after eight bars and nothing can hold it. A save could hold it only for the tune (its cells have room
   for a two-bar rhythm; the low pattern has 16 cells, so a two-bar rhythm would not fit), and it would need an undo and a word for "this part is yours". Worth doing
   only if the answer is heard as yours.
4. Eight bars, one free sixteenth, three taps, ten taps a bar before thinning: all unheard.
5. The hanging MIDI note above: fix it in its own change?
