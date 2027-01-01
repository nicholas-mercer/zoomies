# A sound you can trust and share

One sprint, three things, while the owner listens to 1.10.0-beta1 on an FM-1. **No new sound went into the instrument.** The ordinary build is `main`'s
(4a3a87f, 1.10.0-beta1), sample for sample and MIDI message for MIDI message: 49 minutes of the whole simulator, twice (`python3 tools/lab/steady.py 4a3a87f now`).

1. **What one loudspeaker loses.** RUST CLAWS' and TOY BOX's chords are gone wherever left and right are added, exactly. Rendered, measured, made listenable, with
   one experiment for RUST CLAWS that is in no ordinary build. [MONO.md](MONO.md)
2. **Hearing a shelf sound before putting it on.** The card says what a sound is meant to be and whether anybody listened, and offers two clips. Website only.
   [RECIPES.md](RECIPES.md)
3. **The recorder's test that failed one run in six.** It was a small real fault: a busy page put a few milliseconds of silence at the front of the file. Fixed in the
   recorder, five lines, and the test no longer depends on luck. Website only. [RECORDER.md](RECORDER.md)

## Listening

```bash
sh tools/audition.sh
```

About a minute; needs `numpy` and `scipy`. It opens one page with two links: the loudspeaker page, and the shelf's six clips. It writes nothing in the repository.

The site's changes are on the pull request's preview: the Play page, "Keep and share", "Just the sound".

## Five minutes for the owner

1. **One minute, the FM-1's own speaker.** A fresh RUST CLAWS (SWIRL at nothing, DREAMY in the middle). PICKLES all the way up, the other three pets down, headphones
   out. **Are the chords there?** Yes: the speaker doesn't add left and right, and nothing is wrong on the FM-1. No: it does, and RUST CLAWS has had no harmony there.
   This is the one thing nobody could find out without the device.
2. **Two minutes, `sh tools/audition.sh`, the first link.** RUST CLAWS as it is against the experiment, "both sides" on headphones: is the experiment still RUST
   CLAWS? Then "added" for each: are the chords back enough to matter? It also gives the chords a room for the first time; with ROOMY up, is that right or wrong?
3. **One minute, the preview's Play page.** Just the sound, a sketch of ours: does the card tell you what you'd want to know? Mute Zoomies, play both clips. Is
   eleven seconds of a phrase that isn't yours enough to choose by?
4. **One minute, the same page.** Start keeping the sound, play, save, open the file. Nothing should be different from before.

Then say which, and nothing else is needed:

- the experiment: **take it** (a release with its own number), **another number** (`cross` from −0.8 to −0.2 are in the page's table), or **leave RUST CLAWS alone**;
- the clips: **keep**, **longer or another phrase**, or **take them out** (the card's words stay either way);
- any shelf sketch you listened to and would stand behind: it gets `"listened": true` and your words in `heard`.

## What is still not known

- **What an FM-1's own speaker does with left and right.** Step 1 above.
- **What the experiment sounds like, and the three sketches.** Whoever made them can't hear.
- **A phone, Safari, Firefox, a screen reader.** The site's tests are Chrome, on a computer, with Chrome's phone-sized screen. That is not a phone.
- **The experiment on an FM-1.** Its package is built by this pull request's checks (`zoomies-fm1-EXPERIMENT-mono`) and was not built or run here: this Mac has
  no compiler for the chip.
- **Whether CI's one failed recorder run was the fault that was fixed.** Its log wasn't kept.

## What comes next, in this order

1. **The owner's listening**: 1.10's three places, CHOP and SNAG ([the listening page](../character-and-performance/README.md)), and the RUST CLAWS experiment
   with the speaker question above. Decisions about sound wait for this.
2. **The shelf and the recorder, used**: a sketch or two listened to and marked so, or replaced by sounds somebody made by ear; a recording made on a phone and in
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
| 4 | the last | This page, the audition command, the roadmap | Revert alone |
