# Only the sound: the contract

Written before the code. What a Zoomies promises when it is asked to change its sound and nothing else. The code is `sound_read` and `sound_fits`
(`app/save/creation.c`), `sound_in` (`app/app.c`) and `zoomies_look_sound_ask` (`app/web.c`); the tests are `tests/sound_only_test.py` and `tests/share_test.mjs`.

## Why it was needed

Until now a sound was put on by sending the whole creation again with other numbers on its knobs (file 0 of the companion protocol). The instrument then did what
it does for any creation that comes in (`app_file_commit` → `become` → `apply(0)` → `play_become(&set, 0)`), and that, measured in `tests/sound_only_test.py`:

| Lost or reset by the old way | Why |
|---|---|
| Which notes are your own (the rings) | `play_become` is told "nobody knows whose notes are whose" |
| Yarn still in the air, and Pancake's pending answer | the music is replaced by the file's, which has neither |
| Up to a round trip of the tune | the file is what was playing when it was *read*, and it is played from there |
| Hands on PAWS ON | `apply` lets go of every gesture (`lean_drop`) |
| The ten seconds in which HOME puts notes back | `apply` ends them (`ui.out_t`) |
| A stopped band stays stopped | a creation that comes in starts playing |
| HOME's memory | it is taken for the whole creation before, and going back to it is a musical reset too |

## The request

A **sound note**, 48 bytes, little end first, written to file 0 ("what is playing") the way a creation is: begin, data, commit, with the protocol's CRC-32 over it.

| At | Bytes | What |
|---|---|---|
| 0 | 4 | `ZSND` |
| 4 | 1 | version, 1 |
| 5 | 1 | engine (`SAVE_ENGINE`, 3) |
| 6 | 2 | length of what follows before the check sum, 36 |
| 8 | 1 | the place it is for (`vibe`, 0 to 8) |
| 9 | 1 | flags. Bit 0: HOME may take this back. All other bits 0 |
| 10 | 2 | 0 |
| 12 | 4 | CRC-32 of the 28 knobs the asker last read from this instrument: the sound it believes is playing |
| 16 | 28 | BRIGHT to PICKLES, each 0 to 100 |
| 44 | 4 | CRC-32 of bytes 0 to 43 |

**Accepted fields: those, and no others.** The four mischief knobs (TANGLE, LEAP, TRIP, LEASH) are music and cannot be sent. PAWS ON gestures are not in it:
they were never part of a creation.

**Checked whole before one knob moves**, in this order, and any failure changes nothing at all:

1. Size, tag, check sum, version, engine, length, the unused bits and bytes, every knob 0 to 100, the place a number this Zoomies has (`sound_read`, shared by
   the FM-1 and the page).
2. The place is the one playing now. A sound means something only in the place it was made for ([CONTRACT.md](../character-and-performance/CONTRACT.md)).
3. The 28 knobs playing now are the ones the asker said it saw. If a knob was turned, a box opened or another sound put on since, it is refused: the asker
   looks again and shows the player what would change *now*.

The hidden sound of the place (its "mark") is not checked by the instrument. It is the page's to warn about, as before.

## Who it applies to

The instrument that receives it, and what that instrument is playing when the commit arrives. There is no device number in it. What keeps a late request off
the wrong instrument:

- The page makes a note from what it read over **one connection** and sends it over that same connection. A connection that went away stays gone (`carry.js`,
  `gone`); plugging in again is a new one, and nothing made for the old one is sent on it.
- The note names the place and the sound it was made against. Another instrument, or this one later, takes it only if it is in that place with exactly that
  sound, and then it does exactly what the player was shown.

**The tune is deliberately not part of the check.** An uncaught tune changes all the time, and a sound that could only go on a tune that stood still could
never go on. Tempo, key, the seed, who is awake, caught or not: none of it is looked at, and none of it is touched.

## What happens when it is taken

In the main loop, where every file from a computer is handled: never in the audio interrupt, no flash, no allocation, no waiting.

- `set.p[0..27]` become the note's numbers, and the 28 targets of the sound are handed over **together, with the interrupt held off** (`plat_lock`): the audio
  sees the old 28 or the new 28 at its next block, never a mix. From there each glides as any knob does (about 35 ms).
- Nothing is asked of the music. No `play_become`, no command in the queue: the seed, patterns and where each is, what was learned, rings, yarn in the air,
  a pending answer, caught or not, tempo, key, whether it plays, and the input rules are not read and not written.
- **A hand on PAWS ON stays on.** The base moves under it; the gesture goes on from the new base, and letting go comes back to the new base.
  A creation read, saved or shared meanwhile has the base numbers, as always.
- The pets are not told (no mood changes: moods can get into the music).
- It counts as a change for "your place", which is written on its usual schedule, exactly as after a knob is turned. **No box is written.** Keeping it is
  SAVE, as ever.

**The same sound again is nothing.** If the 28 numbers are the ones playing, the answer is "taken" and not one byte, message, save timer or HOME step changes.

## The answer

The commit's own answer, as for any file: **0, it is on**, or **6, it was refused and nothing changed** (the FM-1's screen says which: another place, or the
sound was changed meanwhile). The page then reads what is playing again to say why in its own words.

**No answer is not a no.** If the commit's answer is lost, the page says it doesn't know, reads what is playing, and tells the player which it was. It never
sends the note a second time by itself. The transport underneath may repeat a *frame* whose answer didn't come: a data frame again is not written twice, and a
commit again is answered "out of order" and does nothing (`base/docs/COMPANION.md`), so one press is one change at most. And a note sent twice on purpose is
refused the second time, because the sound it was made against is no longer the one playing.

## HOME

The one undo step there is stays one.

- A note with flag bit 0 (**the page's "Put this sound on"**) takes HOME's memory for **the sound alone**: the 28 numbers from before. Hold HOME: "back to
  before the new sound". It puts those 28 back through the same door, and nothing else: no rewind, the rings stay, a stopped band stays stopped. Hold again:
  the new sound is back.
- A note without it (**going to the reference and back, Round 2**) doesn't touch HOME's memory at all. Comparing ten times leaves what HOME would do exactly
  as it was.
- Notes of your own still go first, as before: thrown after the sound, they come out before the sound goes back.
- Whatever took HOME's memory before is replaced, as by any big change. Anything that takes it afterwards (a new tune, a box, a place, a creation from a
  computer) replaces this.
- HOME shows what it will do before it does it, and letting go in time still cancels. If a sound arrives while HOME is held, it does nothing and says so.
- Knob turns are not undone by HOME, as before. Nothing else about HOME changed.

## Older Zoomies

A Zoomies that can do this says so: `sound=1` in the tags of its answer to "who are you" (`APP_COMPANION_EXTRAS`, which was empty before). The page asks
first and sends a sound note only to one that says it. To 1.10.1-beta1 and earlier it offers the old way under its own name, with its losses listed, or
nothing. It never falls back by itself.

(An older Zoomies that is sent a note anyway, by a tool, answers 6 and says "NOT OPENED: that is not one of ours". Nothing changes.)

The file list is as it was: seventeen files. Nothing about a `.zoomies` file, a box, a link or the flash changed, and `SAVE_VERSION` is still 5.
