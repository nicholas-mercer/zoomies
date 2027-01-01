# Three places, a little more themselves

A place is a starting point ([CONTRACT.md](CONTRACT.md)). This is about the half of it no knob shows: what the pets are made of there, how the chords sit, how G speaks.
Three places have a new one. They are in `app/trial/worlds.h`, and since 1.10.0-beta1 they are what those places sound like ([README.md](README.md)); below, "candidate" is
the new one and "today's" is 1.9.0-beta1's.

**Nobody has heard these.** Whoever wrote them can't. They were made from what each place is meant to be ([docs/implementation/VIBES.md](../implementation/VIBES.md))
and from measurements of one phrase played in every place. Measurements say that two sounds differ and how. They don't say which is better.

## What every place is for

The eight on the shelf, in one line each, with what would spoil it. These are the briefs a change is held against.

| Place | It is | It is not |
|---|---|---|
| **BIG ROOM, SMALL CAT** | Dancing alone and feeling it: wide, deep, moving with the pulse, one line with body | A wall of sound, a build that is only louder |
| **BLACK FUR** | Weight. Something large is asleep: low, dark, few notes | Sparkle, or hurry |
| **RUST CLAWS** | Trouble. A machine about to come apart: grit, a clang out of tune with itself, a short hard room | Politeness, or mush |
| **SUNBEAM** | An afternoon with nothing in it: a soft round bell, a small warm room | Tension, or a straight beat |
| **3 AM** | A small creative moment, late: a soft hollow key up close, short warm chords, gaps | Tape hiss, wrong notes on purpose, being SUNBEAM |
| **RAINY WINDOW** | Staying in: soft, low, slow to arrive and long to leave. **Protected: he likes it as it is** | Bounce, a sharp edge, or anybody improving it |
| **LASER POINTER** | Not being able to stop: narrow, resonant, snapped shut, near mono | A long note, or a rest |
| **UNDER THE SOFA** | Heavy and strange, and you want to go nearer: G has the tune, something small answers | Another dark preset, a sub nobody can hear, horror |

TOY BOX left the shelf earlier. A creation kept in it still plays there. It is not a candidate for anything; it is only tested, so that it stays as it was.

## What was measured first

`python3 tools/trial/fingerprint.py` plays the same sixteen beats in every place, each pet alone and dry, then all four in the place's own room, and measures them.
What it found in the instrument as it is:

- **Pancake's tune is dark and much the same everywhere.** Its middle of weight is between 440 and 770 Hz in all eight places.
- **Mr. Pickles' chords are nearly one sound.** 250 to 525 Hz in every place.
- **In 3 AM the chords are the loudest thing**, 5.7 dB above the key that is meant to be the one making something. That key measures close to SUNBEAM's, the place
  3 AM must not be.
- **In UNDER THE SOFA the small thing that answers is louder than G**, who has the tune: 1.6 dB above him.
- **In BIG ROOM the chords hardly open when struck**, so the pump and the echoes have a steady wash to work on.

## The three candidates

`python3 tools/trial/worlds.py` prints this list from the two rows themselves, so it can't fall behind the code. Everything not listed is the place's own: tempo, key,
mood, swing, zoom, where all 32 knobs start, and every rule of its music.

### BIG ROOM, SMALL CAT

After: the chords are the glow. They open when struck and close again, sit wider, and the line ends where its note ends, so the pulse has something to breathe in.

| Changed | From | To | |
|---|---|---|---|
| `chord.cut` | 1000 | 1350 | The chords' filter, Hz |
| `chord.touch` | 0.5 | 0.9 | Octaves it opens when struck hard |
| `chord.cross` | 0.4 | 0.25 | His two saws in each ear: lower is wider |
| `chord.under`, `over` | 0.9965, 1.0035 | 0.9955, 1.0045 | How far the two saws are from the note |
| `lead.cut` | 0.4 | 0.6 | How firmly Pancake's note stops where it ends |

Measured: the chords alone are 36 Hz brighter and 2.9 dB wider (side against middle, −7.3 to −4.4 dB). Its own music is as loud as before to the tenth of a dB, a
little wider (−6.4 to −5.4 dB) and peaks 1.2 dB higher, still 3.9 dB under full. **The risk:** width is paid for in mono. The chords lose 1.3 dB on one speaker
where they lost 0.7, and the whole phrase 1.0 where it lost 0.8. That is small, and it is the direction to watch on the FM-1's own speaker.

### 3 AM

After: the one who is making something comes forward, and the chords under her are short. Her key is hollow.

| Changed | From | To | |
|---|---|---|---|
| `pancake.loud` | 0.47 | 0.6 | Pancake against the others |
| `lead.bell` | 1 | 3 | METAL's second sine: a twelfth above, not an octave. Hollow, as a clarinet is |
| `chord.out` | 0.0007 | 0.0014 | The chords let go twice as fast |
| `chord.cut` | 760 | 700 | And are a little darker |

Measured: Pancake alone is 1.9 dB louder and the chords 0.2 dB quieter, so the gap between them closes from 5.7 to 3.6 dB. The whole is as loud as before (0.1 dB on the
phrase, 0.3 on its own music), no wider, and loses nothing more in mono. **The risk:** `lead.bell` only does anything when METAL is up, and 3 AM starts with METAL at 8
of 100. So the hollow key may be nearly inaudible until that knob is turned. If so, the honest fix is where METAL starts, and that is a knob, which a kept creation
has its own number for.

### UNDER THE SOFA

After: G's notes begin. A third of his body is a string he plucks, and his mouth snaps open at the start. What answers him is smaller than he is.

| Changed | From | To | |
|---|---|---|---|
| `voice.string` | 0 | 0.35 | 0: his body is two saws. 1: a string he plucks |
| `bass.pluck` | 1.0 | 1.5 | Octaves his filter opens as he plucks |
| `pancake.loud` | 1.21 | 0.9 | The small thing that answers |

Measured: the answer is 1.8 dB quieter and G the same, so he leads by 0.1 dB where he trailed by 1.6. His notes have more of a front: crest 11.8 to 15.2 dB. Less of
him is under 120 Hz (33.0% to 28.4%), which is the brief's own wish: weight from the middle of his voice, not from more sub. **The risks:** a string in G's body costs
about 4% more on a computer, unmeasured on an FM-1. And "plucked" can turn into "twangy", which would be a different animal. That is a thing only ears can say.

## What was checked

- **The notes are the same.** In all three places, what goes out over MIDI is identical with and without the candidates, over 40 seconds with a key thrown and the
  tune caught (`tests/trial_test.py`). Only the sound differs.
- **Only those three differ.** Every other place, TOY BOX included, is the same to the sample.
- **Not just louder.** Every candidate is within 0.5 dB of today's on the phrase and on its own music.
- **No new saturation.** Peaks stay 2.4 dB or more under full; nothing was added that drives anything harder.
- **No extra sub.** Under 120 Hz: BIG ROOM 5.9% to 6.2%, 3 AM 19.8% to 18.3%, SOFA 21.4% to 23.6% on their own music.
- **RAINY WINDOW was not touched.**

## Which kept creations would sound different

Since 1.10.0-beta1: every creation whose place is one of the three. In a box, in a `.zoomies` file, in a link, in "your place". Their bytes don't change and
nothing is migrated; they open as before, play the same notes, and sound like the new version of their place. Of the website's four examples, FUZZY TOEBEANS is in UNDER
THE SOFA and would change; the other three would not. There is no way to keep "the old 3 AM" for an old creation short of a new place number, which is how TOY BOX was
kept. Creations in the other five places are untouched.

Sound recipes made before would still apply, and would say that the place has been changed since ([RECIPES.md](RECIPES.md)).

## Found on the way, not fixed

**Two places nearly vanish on one speaker.** RUST CLAWS' and TOY BOX's chords are two saws in opposite phase, left against right (`chord.cross` −1.0). In mono they
cancel: the chords alone are gone (−120 dB), and the whole phrase loses 4.8 dB in RUST CLAWS. BLACK FUR's chords (−0.5) lose 10 dB alone. The FM-1's own speaker is one
speaker. This is how those places have always been and nothing here changes it; it is outside the three this sprint was for. It should be listened to on the FM-1's
speaker before anyone decides whether it is a fault or the hollow sound it was meant to be.

**Since then:** rendered, measured and made listenable, with one experiment for RUST CLAWS, in [docs/trust-and-share/MONO.md](../trust-and-share/MONO.md). It is exact
cancellation wherever left and right are added. The owner has since heard the chords on his FM-1's own speaker, so it doesn't add them, and chose the
experiment as RUST CLAWS' sound for the places that do (31 December 2026; in no release yet).
