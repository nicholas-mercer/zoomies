# CHOP and SNAG

Two gestures for a hand on PAWS ON (`TRIAL_PUNCH`, `app/sound/punch.h`). In the ordinary instrument since 1.10.0-beta1 ([README.md](README.md)), before anybody had heard them.

## What other instruments do, and what was taken from it

Read in the makers' own manuals.

**Polyend Tracker+**, manual v1.2, chapter 12 "Performance Mode", pages 302 to 310.
- The pads are a grid: a column is an effect, a row is how much of it, and the first row of every column is "off" (12.2, p. 303; 12.7, p. 310).
- A pad latches: "The effect is retained once pressed." Holding the pad while turning the jog wheel makes it momentary, and it reverts on release (12.2, step 6).
- Each effect has three preset amounts, shown as numbers (12.4, p. 305).
- Which tracks it applies to is chosen with the screen buttons, lit red (12.3, p. 304).
- The manual doesn't say that a punch-in is quantised, and says nothing about tails.

**Roland SP-404MKII**, Reference Manual (the web edition, reference_v4, 2024; it has no page numbers).
- An effect button latches ("Adding effects to a sample (BUS FX)"). Momentary is its own thing, EFFECT GRAB: hold VALUE and press the effect ("Turning Effects on/off
  at the desired timing").
- Depth is three knobs, CTRL 1 to 3 ("Editing the effects").
- DJFX Looper has a LENGTH (0.230 to 0.012 s), a SPEED and a switch; Scatter has a TYPE, a DEPTH and a SPEED.
- What happens to a tail on release wasn't found in it.

What Zoomies already had is closer to both than it looks: four columns of four keys, further right is more, and everything momentary. So the new ones use the same
grid and the same hand. Taken over: **an amount is a key, not a knob** (the Tracker's rows); **momentary is the default and there is no latch** (the SP's EFFECT GRAB
is what PAWS ON always was); **a repeat has a length you choose** (the Looper's LENGTH, here as four keys). Not taken: latching, per-track targets, and anything that
would need a page.

## What was there already

PAWS ON: white keys in four groups. WOBBLE, SHINE, BLOOM, PUMP by themselves; with FX, "in time", the first two become PULSE and SWELL and follow the beat.
All of them move settings the knobs also move, never past where the knobs could go, and glide back to where the knobs are.

The black keys' toys (STUTTER, BACKWARDS, ZOOMIES, UP) change the *music*: they reach over MIDI too. DIVE is the one black key that is only sound.

What was missing: nothing cut the sound up in time, and nothing held on to a moment. STUTTER repeats two steps of the *tune*, from the music; it can't catch
what was just heard, echoes and all.

## The two

Both are in the "in time" bank, where the beat is known, on the keys BLOOM and PUMP have when it is off. That is a borrowed place for a trial, not a decision.

### CHOP, white 9 to 12

The tune, the sparkles and the chords are cut to pieces on the music's own grid. The echoes and the room ring on through the gaps.

| Key | Pieces | How deep |
|---|---|---|
| 9 | eighths | 65% |
| 10 | eighths | all the way |
| 11 | sixteenths | all the way |
| 12 | thirty-seconds | all the way |

### SNAG, white 13 to 16

What was just played is caught and goes round while the key is down. G plays on under it.

| Key | What goes round |
|---|---|
| 13 | the last beat |
| 14 | half a beat |
| 15 | a quarter |
| 16 | an eighth |

## The contract

| | CHOP | SNAG |
|---|---|---|
| **Begins** | Within 10 ms of the key. Its grid is the music's ticks, so a piece always begins on a beat or a division of one | At once. What goes round is what ended when the key went down |
| **What it acts on** | The band above about 150 Hz, before the echo and the room | The same band, after them |
| **What it never touches** | Everything under about 150 Hz: G's low end, and the low notes of the others | The same. G's whole part plays on |
| **Depth** | By key, above | Length by key, above. At the press, from the tempo then |
| **Another key of the same four** | Changes at once | From the next time round |
| **Both at once, or with PULSE and SWELL** | Yes; they don't know of each other | Yes |
| **Held again while it is going home** | Goes on from where it is | Catches anew |
| **Let go** | Open again within 40 ms | The band is back within 6 ms. What was caught comes round once more as the place's own echo, as loud as ECHO has it, and fades as an echo does |
| **A knob turned while held** | The knob does what it does; nothing here reads or holds a knob | The same |
| **PLAY stops the music** | Let go of within 200 ms. PLAY again with the key still down: nothing, until it is pressed again | The same |
| **From the top, or a jump in the clock** | Let go of: the beat that was meant is gone | The same |
| **Another page, HOME, another place, a box, undo** | `app.c` lets go of every PAWS ON key first, as it always did | The same |
| **FX while held** | It goes home; the key that is down is BLOOM's from the next press | The same, PUMP's |
| **Panic, or a new creation** | Off, and whatever is held has to be pressed again | The same |
| **External clock** | Its grid is the ticks the clock gives. A tempo that moves is followed | Its length is from the tempo at the press, and doesn't bend while held |
| **A key-up that never comes** | The same as any PAWS ON key: leaving the page, HOME or PLAY ends it. In the browser, a window that loses the keyboard lets every key go | The same |
| **In a save, a file, a link, a recipe, a learned phrase, undo** | No. It moves no setting and is part of nothing that is kept | No |

**There is no base sound to go back to**, because neither gesture moves a setting. Each holds one gain, and letting go lets the gain go. So "back to where the knobs are
now" is true by construction, whatever was turned meanwhile.

### SNAG, exactly

The one new algorithm of the sprint. It has no memory of its own.

- **What it reads:** the echo's left memory (`echo_l`): one second of the band above 150 Hz, both sides summed to one, half the sample rate, 16 bits. This is the echo's
  own input, so what goes round includes the echoes that were sounding.
- **Whose it is:** the audio interrupt's, as the echo is. Nothing else reads or writes it.
- **While held, nothing is written there.** The echo stops taking in sound, and what it was saying dies away under the stretch in a few milliseconds. The room goes on, fed by what goes round. Letting go, it writes on from the very
  place it stopped.
- **Where the stretch is:** the frames that end where the echo's write position was at the press. So it is always the most recent sound, and never reaches past
  what the memory holds.
- **How long:** a beat at the tempo of the press, or a half, quarter or eighth of one. If a beat is longer than the memory can hold (under about 60 BPM), it is halved until
  it fits. Never shorter than 9 ms.
- **The seam:** the last 2 ms of the stretch are faded into what came before it, so going round is not a click.
- **Channels:** one. What went round is in the middle. The live band makes way for it completely, so the picture narrows while it is held.
- **Level:** as it was stored: as loud as the band's middle was. Measured, holding it changes the whole by −2.2 to +1.4 dB across all nine places.

## What was measured

`tests/punch_test.c`, every place, each of the four keys of each, two runs of the same seed with and without the hand:

- **Heard:** what differs from the run without the hand is −11 to −4 dB against the music for CHOP and −4 to +2 dB for SNAG. The whole is −2.1 to −0.5 dB with CHOP held and −2.2 to +1.4 dB with SNAG.
- **The low end stays:** within 0.6 dB of the run without the hand for CHOP, and −1.3 to +0.4 dB for SNAG, in every place. (The first version cut the others' low notes with the band and lost up to
  3.9 dB in UNDER THE SOFA and LASER POINTER. That is why both now leave everything under 150 Hz alone.)
- **Peaks:** CHOP's are never above the run without it; SNAG's at most 0.04 of full scale above, and the highest anywhere is 0.85 of full. No sum goes wrong.
- **No jump:** the biggest step from one sample to the next is no bigger than the music's own.
- **No knob moved, and the music not told:** the knobs as set and as heard, and the whole of the music's state, are identical to the run without the hand.
- **The band comes back:** eight seconds after letting go, the two runs differ by −105 dB or less.
- **Costs nothing measurable** on a computer: a block takes the same time with either held. 84 bytes of state. On an FM-1: not measured.
- **A build with them in it is the ordinary one wherever they aren't used**, to the sample.

## The third, not built

HAZE: hold, and the room stops decaying, so what was in it hangs. It was not built. BLOOM already opens the room and the echo on the same hand, and a second wash
beside it would be the same gesture twice; and a room that doesn't decay needs its input shut and a limit on what is already in it, which is a second new algorithm.
Two were allowed to stay; two were built.

## What isn't known

Whether either is any good. Whether CHOP at thirty-seconds is a sound or a buzz. Whether SNAG's single channel is a charm or a fault. Whether its echo tail on
release is what a hand expects. Whether they belong in the "in time" bank, or in place of something, or nowhere. And everything about an FM-1.
