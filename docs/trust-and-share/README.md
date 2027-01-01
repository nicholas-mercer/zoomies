# A sound you can trust and share

One sprint, three things, while the owner listened to 1.10.0-beta1 on an FM-1. Up to bb3138f no new sound went into the instrument: the ordinary build was `main`'s
(4a3a87f, 1.10.0-beta1), sample for sample and MIDI message for MIDI message (`python3 tools/lab/steady.py 4a3a87f now`, 49 minutes, twice). **Then he listened and
chose, and one sound changed: RUST CLAWS' chords** ([below](#what-the-owner-decided)). With `TRIAL_WORLDS` back at 7 it is still 1.10.0-beta1's to the sample.

1. **What one loudspeaker loses.** RUST CLAWS' and TOY BOX's chords are gone wherever left and right are added, exactly. Rendered, measured, made listenable, with
   one experiment for RUST CLAWS, which the owner then chose as its sound. [MONO.md](MONO.md)
2. **Hearing a shelf sound before putting it on.** The card says what a sound is meant to be and whether anybody listened, and offers two clips. Website only.
   [RECIPES.md](RECIPES.md)
3. **The recorder's test that failed one run in six.** It was a small real fault: a busy page put a few milliseconds of silence at the front of the file. Fixed in the
   recorder, five lines, and the test no longer depends on luck. Website only. [RECORDER.md](RECORDER.md)

## Listening

```bash
sh tools/audition.sh
```

About a minute; needs `numpy` and `scipy`. It opens one page with two links: the loudspeaker page, and the shelf's clips. It writes nothing in the repository.

The site's changes are on the pull request's preview: the Play page, "Keep and share", "Just the sound".

## What the owner decided

31 December 2026, after the audition page, the clips and his FM-1:

| Asked | Answer | What was done |
|---|---|---|
| Does the FM-1's own speaker have RUST CLAWS' chords? | Yes | Written down: that speaker doesn't add left and right. Heard on one FM-1, not measured |
| The RUST CLAWS experiment | Take it as it is | `TRIAL_WORLDS` 15 in `app/trial.h`: it is the ordinary build's RUST CLAWS. No other number was tried |
| Its chords in the echo and the room | Fine | Nothing |
| The two clips on a shelf card | Keep | Nothing |
| The three sketches | Keep SOFT RAIN and WARM WOOD, not DUST BUNNY | The two say who listened and to what. DUST BUNNY is off the shelf |

TOY BOX was not asked about and is as it was.

**What the RUST CLAWS change means.** Something kept in RUST CLAWS sounds different from now on: the chords are 2.1 dB quieter in each ear, less wide, and in the
echo and the room. Its notes and its bytes are the same. It is in the browser's Zoomies as soon as this is merged, because the website is published from `main`; an
FM-1 has it with 1.10.1-beta1, which the owner asked for on 1 January 2027. From its notes:

> **RUST CLAWS' chords no longer vanish on one speaker.** On a phone or anything else that adds left and right they were gone; now they are there, quieter. On
> headphones they are a little narrower and sit in the room. Something you kept in RUST CLAWS sounds different; the notes are the same.

## What is still not known

- **The new RUST CLAWS on an FM-1.** He heard it in the browser's clips, and heard 1.10.0-beta1's on the FM-1. On 1 January 2027 he said he had tested it on his FM-1 and it ran; which build, which places and how it sounded there weren't said.
- **A phone, Safari, Firefox, a screen reader.** The site's tests are Chrome, on a computer, with Chrome's phone-sized screen. That is not a phone.
- **Whether CI's one failed recorder run was the fault that was fixed.** Its log wasn't kept.

## What comes next, in this order

1. **The owner's listening**: the RUST CLAWS experiment and the speaker question are answered (above). Still his to say: 1.10's three places, CHOP and SNAG
   ([the listening page](../character-and-performance/README.md)), and a release that carries the new RUST CLAWS.
2. **The shelf and the recorder, used**: two sketches are listened to and kept; next, sounds somebody made by ear. A recording made on a phone and in
   Safari. Both are the five-minute kind.
3. **Only then, one expressive gap, chosen by the owner.** The three candidates, none started:
   - *A control modifier* (SEL held for something): evaluated in [SEL.md](../character-and-performance/SEL.md); it needs his yes to move "hold SEL for moods".
   - *Deeper recipes*: a sound that keeps the creation's name and the rings on your own notes. That takes a new message to the instrument or a change to what a
     creation holds ([RECIPES.md](RECIPES.md)).
   - *Another performance gesture*, if CHOP and SNAG turn out to be reached for.

## The checkpoints

Each commit builds for the computer, and the ordinary instrument is the same after every one.

| | Commit | What | Taking it out |
|---|---|---|---|
| 1 | 64de66a, ddf5d66 | The loudspeaker check, its test, the experiment behind `TRIAL_WORLDS` bit 8, and the corrections after a review of the signal path | Revert both. Nothing else needs them |
| 2 | ffee92a | The card's words, the clips, how to add a sound | Revert alone. Website and tools only |
| 3 | 54ae095 | The recorder's first frame, and its test | Revert alone. Website only |
| 4 | bb3138f | This page, the audition command, the roadmap | Revert alone |
| 5 | the last | The owner's choices: RUST CLAWS' chords in the ordinary build, two sketches marked listened, DUST BUNNY off the shelf | Revert alone: RUST CLAWS and the shelf are as before |
