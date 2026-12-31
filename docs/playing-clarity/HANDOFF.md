# Clearer while playing

**Released as 1.6.0-beta1** on 30 December 2026, on the owner's word. No FM-1 result had been reported by then. What follows was written before that.

Branch `feat/playing-clarity`, from `main` at `91d486b` (1.5.0-beta1, merged and published). Words and drawing on the screens there already are. No new page, gesture, knob or word for anything.
And one fix in the browser version, which has nothing to do with the FM-1: see [The Play page](#the-play-page).
**Nobody has tried this on an FM-1.** 1.5.0-beta1 has been played on one, and its sound is what this keeps.

![Ten moments, 1.5 above and this below](../img/playing-clarity/before-after.png)

![Zed's key held, TANGLE turned, let go, then TANGLE turned for everybody](../img/playing-clarity/just-zed.gif)

## Six ways through it

**Bug**: seen in 1.5's own simulator. **Guess**: something a new player may trip over; only watching one would tell.

| | What there was | What was wrong or unclear | Now |
| --- | --- | --- | --- |
| **1. Start, a place, a sound, a question** | Hints in the room, a line under every knob, GLO | **Bug:** SPEED at AMOUNT 0, GAP without ECHO, or the loudness of somebody in bed: the knob moves, nothing is heard, nothing says why | The line says why, in the words the help card had already |
| | | **Guess:** where BRIGHT, FUZZY, BOUNCY and DREAMY do nothing | A small mark in the middle of their threads, and "the middle: adds nothing" |
| | | **Bug:** THE CREW, "who is playing", drew a cat in bed as awake | Asleep, as in the room |
| **2. One pet's TANGLE or LEASH, and back** | Their pattern, "JUST G" for two seconds | **Bug:** after that it said MISCHIEF, with G's key still down | JUST G, with their TANGLE and LEASH, for as long as the key is held |
| | | **Bug:** let go, and it still said "how much G's pattern changes" beside the tune's number; and again for every turn of everybody's | Gone with the key. "How much everyone's patterns change" |
| | | **Bug:** PRESETS with a key down: JUST G in the room of the next place | Leaving the page lets go of them |
| | | **Guess:** LEAP and TRIP are never one pet's, and nothing said so | Fainter while a key is held; turned, it says "always Pancake's" |
| | | **Guess:** nobody finds the gesture | MISCHIEF's own line says it, and one hint in the room until it has been done once |
| **3. Catch, let go, go back, undo** | CAUGHT IT, the "caught" chip, LET GO | **Bug:** while Mr. Pickles is on his way, up to two bars, none of it was shown | What you did comes first, then the dog |
| | | **Bug:** LET GO said the boys can get at it, with TANGLE at 0 for everybody | "free, but TANGLE at 0 holds them" |
| | | **Bug:** held patterns of unequal length were called "just so, round and round" | "held, lengths sliding" |
| | | **Bug:** UNDONE, whatever it was, and the same when a second hold brings it back. After ARP and then SEQ it is the ARP that goes | "UNDONE: the new tune", then "BACK AGAIN: the new tune" |
| **4. Throw, repeat, learned** | "threw it back! Again? I'll keep it", "twice! That's my tune now!", hearts | Clear. Left alone | |
| | | **Bug:** into a caught tune a note goes for good, and nothing said so | INTO THE TUNE, once for a handful of keys |
| **5. Pack and open a box** | Its name, "is in the box" | **Guess:** will it be as it was, or move on? | "caught as it goes" or "will carry on", both ways |
| **6. Notes from outside** | A message when FX is held | **Guess:** which it is now, a minute later | SPACE, the page FX opens, always says it |
| | | **Bug:** tapping a tempo with a clock leading said 124 while 95 was playing | "FOLLOWING: the clock that comes in sets it" |

A screen reader hears whose knob it is, what WHERE and GAP are set to in words, and all the messages above. Holding a key is said once; letting go isn't.

## What didn't change

- **The sound and the music.** `app/sound`, `app/music`, `app/play.h`, `app/save` and `app/pets` have no change, and the audio interrupt does nothing new.
- **What the same hands play.** 30 scripts, 32 minutes of playing, on 1.5 and on this, with the simulator's load reading held at 5%: the same 19,003 MIDI messages and every sample the same, in all 30. With the load read from the Mac's clock, as the simulator normally does, one of them can differ: see [gaps.txt](#gapstxt).
- **Saves.** The same format and version. One spare bit of "what you have tried" is used, for the new hint.
- **Every gesture and its timing.** One thing a key does differently: with a pet's key down for under half a second at MISCHIEF and PRESETS turned meanwhile, letting go no longer counts as a tap.
- **The words file.** The same one, `0c305c9e45.json`.

## Checked

- `tests/run_tests.sh`: all passed. New: `app/tests/clear.txt`, which reads what the foot of the screen says after each step above. 1.5 doesn't pass it.
- Every line shown in every script fits the foot.
- `tests/run_site.sh`: all of it, on this Mac and in CI.
- In a browser: a pet's key held with Shift-click, KNOB 1 turned, let go; HOME with Enter.
- Looked at: the ten pairs above, the clip, and UNDER THE SOFA.

## The Play page

One check, "no copying allowed", failed in the full site run on this Mac and passed alone. 1.5 did the same. The clipboard had nothing to do with it: copying was refused, as the test asks, and the page never got a tune to make a link from, because **the instrument in the browser had crashed.**

- **When.** Something asks it for a file before it has made its first sound, within about a twentieth of a second of Switch on. The test presses that fast; a person hardly can. It then stays silent, and the page says it "stopped answering", until it is switched off and on.
- **Why.** At its first sound the simulator's code looks up an environment variable. A browser has none, and fm1-base's page answers "done" without saying how many there are. The C library then took whatever was in memory for the number, and stopped.
- **The fix.** `app/web.c`, which only the website's build has, says there is nothing to look up. `base` is as it was. The same gap is in fm1-base's own `web/emu/worklet.js`, for its author to know about.
- **Shown.** Pressed at once, copying refused, 1 of 7 got the link by hand before the fix, and 5 of 5 after it. `tests/share_test.mjs` now asks before the first sound, with no browser and no timing in it: it fails on the old instrument every time. The test that found this is unchanged.

## gaps.txt

Here 1.5's simulator doesn't always give the same samples twice, and neither does this one. It isn't the saving, and it isn't these changes.

- **Why.** When a block takes over 88% of its time, Zoomies plays one note fewer for a while (`app/load.h`). The simulator reads that from the Mac's own clock, so when the Mac is busy for a moment, a note goes. `gaps.txt` runs for almost 15 minutes, by far the longest, so it is the likeliest to catch one.
- **Seen.** Three runs of each, one at a time. Four had no block over 88%, and those four are the same to the sample. The other two had one (1.5: 301% at 427.3 s) and four (this: 144% at 431.3 s, then three more), and they differ from there on: first at 427.317 s and 431.311 s.
- **How much.** From then to the end, about 450 s, they don't come back to the same samples. At most -14 dBFS apart, -28 dBFS on average, while the music itself is at -31.0 in both. So it's the same music at the same level, but not the same waveform.
- **Made to happen.** Load held at 5%: 1.5 and this are the same, twice each. One 200% block put in at 314 s: 1.5 differs from itself from 314.010 s, and this is the same as 1.5 with that block, to the sample.
- **Not known.** The runs before these didn't write down their load, so for them this is the likely reason, not a shown one. The simulator says nothing about how often an FM-1 does this.

## Trying it

**The package.** An FM-1 with 1.5.0-beta1 on it doesn't have these words, though the sound is the same. It takes this branch's own package. The [pull request](https://github.com/nicholas-mercer/zoomies/pull/27) names it, with its checksum and the commit it was built from. It's a test build, not a release, and the web installer still offers 1.5.0-beta1.

**In the browser** you can check what it says and when: every message below, two keys at once (Shift-click holds one), UNDONE and BACK AGAIN, the boxes, and a clock if the browser is let at your MIDI ports. Not how it feels, how it reads on the real screen, or whether it keeps up.

**Five minutes with an FM-1:**

1. HOME, HOME. Hold black key 3 (Zed) for five seconds. Does JUST ZED stay all that time?
2. Still holding, turn KNOB 1. Let go. Is she still playing, and has her name gone?
3. Hold two of their keys, let go of one. Is it clear whose knobs they are?
4. With a pet's key down, turn PRESETS to another vibe, and once tap HOME. Is anybody's name left behind?
5. REC, and SEQ while it builds. Do you see CAUGHT IT? Do you miss the dog's line?
6. ARP, a few bars, hold HOME till UNDONE and let go. Hold it again: BACK AGAIN. Do you know each time what you got?
7. SAVE, an empty box, then open it, once caught and once loose. Does the line tell you enough?
8. With a clock coming in, THE BAND, and tap a tempo. Does it say FOLLOWING, and is the number the clock's?
9. 3 AM and BLACK FUR: can you read the faint LEAP and TRIP with a key held, and on SPACE the line about notes, at arm's length?

## For you to decide

Undo for SEQ, a TANGLE for everybody that keeps them different, and a word when notes are turned away: [PROPOSALS.md](PROPOSALS.md). Recommendations only. None is built.

## Still open from 1.5, and not touched here

Nothing has been measured on an FM-1 for this branch. 3 AM's load has never been read. RUST CLAWS' 79% is the highest reading so far, and a place that reads zero is one nobody went to, not one that passed. The five late blocks (2, 2 and 1) have no known cause. These changes add nothing to the audio interrupt, but whether the drawing changes the timing at all hasn't been measured either. The protocol is as it was: [DEVICE.md](../sonic-character/DEVICE.md).
