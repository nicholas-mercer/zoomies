# I did that, and I can get back

Branch `feat/understandable-play`, from `main` at `43a84d8` (1.6.2-beta1, the released version, and what everything here is compared with). Released as 1.7.0-beta1 on 31 December 2026, on the owner's word, before any FM-1 had run it. The rest was written before that.
**Nobody has tried this on an FM-1, and no beginner has tried it at all.** Everything below marked as checked was checked in the simulator or in a browser on a computer.

![1.6.2-beta1 above, this branch below](../img/understandable-play/before-after.png)

| | What | Commits |
| --- | --- | --- |
| **Checkpoint 1** | What is yours can be seen, and taken out again. Pages say where their button goes next. No new way to change the sound | `22c8113`, `9d476e2` which puts one thing right, and `860d2d2`, without which none of these builds for an FM-1 |
| **Checkpoint 2** | PAWS ON: white keys that bend the sound for as long as you hold them | `15c2c45` |

`git revert 15c2c45` takes the second away and leaves the first. The sound, voices, tune-making and save format are 1.6.2's: a box or link from either opens in the other.

What other firmwares do, with dates and sources: [RESEARCH.md](RESEARCH.md). What came after 1.7.0-beta1, and the words and marks as they are now: [CONSOLIDATION.md](CONSOLIDATION.md).

## What was wrong

Each of these was made to happen in 1.6.2's own simulator, or read in its code where it says so.

| In 1.6.2 | Now |
| --- | --- |
| A note you threw looks like any other. It goes by itself after half a minute, or stays for good if the tune is caught, and nothing says which | Rings: hollow and shrinking (yours, fading), around a dot (yours, stays), small with ears (Pancake's answer). A corner counts yours, the foot says "fading" or "staying" |
| Two handfuls into a caught tune: HOME takes out the last, and the first can't be reached | A handful at a time, the last first, up to 24 notes. "2 more of yours. Hold HOME again" |
| Holding HOME a bit too long after taking a note out goes on to a clean slate and empties the tune | A hold that takes notes out never goes any further, however long |
| HOME says what it did afterwards | It says what it is about to do while a line fills up. Let go early and nothing happens |
| A tune they learned from you in the first bars can't be undone | It can |
| Whose notes count, moods, and starting asleep are only behind holding FX, SEL and PLAY | Also on a page, HOUSE RULES: SEL three times |
| CLAWS and THE HOUSEHOLD are behind pressing a button again, and nothing says so | "EDIT: CLAWS", beside the page's name |
| The manual said SEQ catches yarn that hangs in the air. It doesn't | The manual says what happens |

![Two notes into a caught tune, out, and back in](../img/understandable-play/take-out.gif)

*SEQ. White keys 4 and 7. Hold HOME until OUT. Hold it once more: BACK IN.*

## Getting around: two ways, and the one we kept

| | A: press again, go on (**kept**) | B: press twice quickly |
| --- | --- | --- |
| Time | None. It goes at the first press | Either every press waits to see if there is a second, or the first page flashes by |
| Collides with | Nothing | Holding GLO, FX, SEL and PLAY, which already mean something |
| Hands | Any speed | Hard for slow or shaky ones |
| Can be shown | The next page's name | A gesture has to be explained |
| Elsewhere | Jiant, FMini-1, Skiff | Jiant and Skiff had a double-tap lock and took it out |

For PAWS ON: **held** (the last black key) is the way in that can't be left on by accident. **Left open** (FX, FX) is for one hand, one finger or a mouse. Both are one page with one look, and no tap ever turns the first into the second.
The last black key was a second REC. The drop is still on REC.

## What a press does

| Where | White key | Last black key | HOME, tapped | HOME, held | GLO |
| --- | --- | --- | --- | --- | --- |
| The room and the knob pages | Throws yarn. Caught: into the tune, for good | PAWS ON while held, then back to this page | The room; from the room, MISCHIEF | Yours out, last first; else back in, within 10 s; else undo, then a clean slate | THE BAND; held with something: a card about it |
| PAWS ON, held | Bends. Throws nothing | Let go: back | The room | As above | THE BAND, and the bend ends. Held for a card: the bend goes on until you let go of its key |
| PAWS ON, left open | Bends. Throws nothing | Nothing | The room | As above | The same |
| BOXES | That box | PAWS ON while held | The room | As above | The same |
| THE BAND | Taps the tempo | PAWS ON while held | The room | As above | Ask a cat |
| Asking a cat | A card, nothing else | A card. Let go of meanwhile: no PAWS ON to go back to | A card | Its card says what it would do now | Back |

A key counts where it went *down*. One held on the way into PAWS ON bends nothing; one held on the way out throws nothing.

Times: a hold's preview shows after 180 ms, HOME acts at its usual hold, a clean slate needs 1.4 s more. For 250 ms after PAWS ON closes by itself, a knob that is still turning is ignored where it would mean something else.

## PAWS ON

![Hold the last black key, WOBBLE, SHINE with it, and let go](../img/understandable-play/paws-on.gif)

*Hold black key 11. Hold white key 4, then 8 as well. Let go of 4, of 8, and of the black key. Back in the room, no yarn, nothing changed.*

| White keys | | At its furthest | In | Out | Hear it |
| --- | --- | --- | --- | --- | --- |
| 1 to 4 | WOBBLE | The filter sways 1.6 octaves each way, the LFO at least about 2 a second | 0.1 s | 0.25 s | [m4a](audio/wobble.m4a) |
| 5 to 8 | SHINE | The filter opens 2 octaves, SQUELCH part of the way to 50 | 0.2 s | 0.3 s | [m4a](audio/shine.m4a) |
| 9 to 12 | BLOOM | ECHO to 72, ROOMY to 80 | 0.15 s | 0.9 s | [m4a](audio/bloom.m4a) |
| 13 to 16 | PUMP | PUMP to 95 | 0.1 s | 0.2 s | [m4a](audio/pump.m4a) |

(In and out: about two thirds of the way.) Those are BLACK FUR from this engine, played by a script: 4 seconds without, 6 held, 8 after. [All four together](audio/all-four.m4a).

- **Depth:** the four keys go 44, 62, 81 and 100% of the way. Of two in one group, the one further right counts.
- **Together:** each has its own things to move, so any number go together. The filter, which two share, never opens beyond 3.4 octaves above the vibe's own, or stays where BRIGHT has it if that is more.
- **With the knobs:** worked out after them, every time, and never written in one. If a knob is already further, the key adds nothing. The LFO's own AMOUNT and WHERE go on as they were, only quicker while WOBBLE is held.
- **Letting go:** back to where the knobs are *by then*. There is no copy of the old sound to go back to, so none can be out of date.
- **It ends** with the key; also with another page, HOME, PLAY, another vibe, undo, a box, a clean slate, an outside clock's stop, and the panic that ends every note.
- **It is never** in a box, a link, undo, or what they learn. Pack a box while bending and the box has the knobs.
- **On a computer:** keys held on the keyboard are let go when the window loses focus. With a mouse: FX, FX and hold a key, or Shift-click keys to hold several.

## Checked

| | |
| --- | --- |
| The same instrument, unless you use the new things | 21 of 1.6.2's own scripts and this branch's: every sample and every MIDI message as in 1.6.2, with the load held at 30 and with the guard at work. The other six use what is new (`tools/lab/steady.py 43a84d8 now`) |
| Bends, in all nine vibes, at the vibe's own settings and with every knob full | Never above 0.85 of full; at most 1.3 dB louder and 2.3 dB quieter while held; no jump: the steps are smaller than those of a knob turned all the way; the numbers afterwards exactly those of the knobs, with two of them turned meanwhile; the music the same (`tests/lean_test.c`) |
| What it costs | On this computer, no difference beyond the timer's own 2% or so. **That says nothing about an FM-1's room** |
| Tap, hold, order of letting go, page changes, help, stop, vibes, boxes, taught phrases | `app/tests/`: `yours`, `handfuls`, `learned`, `rules`, `paws`; and `tests/help_test.py` |
| Browser version | One finger, a mouse with Shift-click, two touches made by a script, keyboard, loss of focus, a cancelled touch. No real touch screen |
| The website | `tests/run_site.sh` |

**Not checked:** anything on an FM-1. Whether the rings can be told apart on its screen at arm's length. With a real screen reader. A cable pulled while bending: MIDI can't start a bend, so there is nothing to be left on.

## Ten minutes with somebody who hasn't played it

> **Use [Watching somebody play](../beta/WATCHING.md) now.** This one was never done, and is kept as it was written.

Don't explain. Read the line out, and write down what they do first. The number that counts is how many they manage without help.

1. *Switch it on. Who is playing?* (2 min. They name a pet or two, or point.)
2. *Add something of your own.* (A white key.) *Which one is yours?* (They point at a ring.)
3. *Take it out again.* (HOME, held.) *Did anything else change?*
4. *Find out how to make one pet, or the sound, scratchier.* (EDIT, and the "EDIT: CLAWS" beside it; or asking with GLO.)
5. *Hold the last black key, and try the white ones. What happened to your notes?* (Nothing: there are none.)
6. *Get back to where you were.* (Let go.) *Does it sound as before?*
7. *Keep it.* (SAVE, an empty box.)

Afterwards, ask: "Was there a moment you were afraid of breaking it?"

## Five minutes on an FM-1, for the owner

Pack your boxes to a computer first. Use CI's test package, and the measuring one only for step 5.

1. **Reading it.** At arm's length: hollow ring, ringed dot, eared ring. Can you tell? And "EDIT: CLAWS"?
2. **HOME.** Throw two, hold. Is there time to read what it says and let go?
3. **Hands.** Black key 11 with the right hand, white 1 to 4 with the left. Is it a reach? Then FX, FX.
4. **Letting go.** SHINE and BLOOM held in SUNBEAM and BLACK FUR. Release the black key first, then the white ones. Any click, any note, anything left on?
5. **Load.** 3 AM and RUST CLAWS, ALGORITHM right up, all four at their furthest, for a minute each. Note the highest load and the late blocks, and the same minute without.
6. Pack a box while bending, switch off and on, open it. Is it the sound you had without the bend?

## For later, and not in here

- Shapes for the bends: a beat-long throw of echo, a wobble in time with the beat. BLOOM's echo is the one there is.
- Any new effect: a freeze, a reverse, a filter of its own. That is sound work, and wants the FM-1's load measured first.
- Bending one pet only.
- Taking out one note of a handful instead of the handful.
