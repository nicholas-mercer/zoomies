# Clearer while playing

Branch `feat/playing-clarity`, from `main` at `91d486b` (1.5.0-beta1, merged and published). Words and drawing on the screens there already are. No new page, gesture, knob or word for anything.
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
- **What the same hands play.** 30 scripts, 32 minutes of playing, on 1.5 and on this: the same 19,003 MIDI messages in all 30, and every sample the same in 29. The other, `gaps.txt`, has the same MIDI too, but there 1.5's simulator gave three different files in three runs; in one of those runs the two builds were the same to the byte.
- **Saves.** The same format and version. One spare bit of "what you have tried" is used, for the new hint.
- **Every gesture and its timing.** One thing a key does differently: with a pet's key down for under half a second at MISCHIEF and PRESETS turned meanwhile, letting go no longer counts as a tap.
- **The words file.** The same one, `0c305c9e45.json`.

## Checked

- `tests/run_tests.sh`: all passed. New: `app/tests/clear.txt`, which reads what the foot of the screen says after each step above. 1.5 doesn't pass it.
- Every line shown in every script fits the foot.
- `tests/run_site.sh`: everything but one check on this Mac, "no copying allowed" on the Play page. Unchanged 1.5 fails the same one there, and both pass when that test runs by itself.
- In a browser: a pet's key held with Shift-click, KNOB 1 turned, let go; HOME with Enter.
- Looked at: the ten pairs above, the clip, and UNDER THE SOFA.

## Five minutes with an FM-1

It says the right thing in a simulator. Whether it helps, only hands can tell.

1. HOME, HOME. Hold black key 3 (Zed). Does JUST ZED come soon enough? Turn KNOB 1, wait, let go. Is she still up?
2. Hold two of their keys, let go of one. Is it clear whose knobs they are?
3. Turn KNOB 1 with nobody held. Did you expect it to set everybody the same?
4. ARP, a few bars, SEQ, a few bars, hold HOME till UNDONE and let go. Is that what you wanted back? Hold it once more.
5. REC, and SEQ while it builds. Do you see CAUGHT IT? Do you miss the dog's line?
6. With it caught, a few white keys. Is INTO THE TUNE help, or in the way?
7. SAVE, an empty box, then open it. Does the line tell you enough?
8. FX: can you read the line about notes at arm's length? Are the faint LEAP and TRIP readable in 3 AM and BLACK FUR?

## Not done, for you to decide

- **Undo doesn't cover SEQ.** After SEQ, HOME takes back what came before it. It says what now. Making SEQ undoable would change how it plays.
- **TANGLE for everybody makes them all alike,** so one turn ends what was set for one pet. Moving each by the same amount would keep it. That is another instrument, so it's only written down here.
- **Notes over USB that are turned away** leave no trace. Saying so needs the audio side to count them.

## Still open from 1.5, and not touched here

3 AM's load on an FM-1 has never been read. RUST CLAWS' 79% is the highest reading so far, and a place that reads zero wasn't measured. The five late blocks (2, 2 and 1) have no known cause. The protocol is as it was: [DEVICE.md](../sonic-character/DEVICE.md).
