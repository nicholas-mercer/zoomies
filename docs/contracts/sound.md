# The sound: what a voice has to do

What the music may ask of the sound, what each knob is for, and what has to stay the same for creations people already have. `tests/contract_test.c`, `tests/feel_test.c` and `python3 tools/lab/lab.py quick` check it.

## Who plays what

| Call | Whose | How many at once | What a new one does to an old one |
| --- | --- | --- | --- |
| `snd_note(note, vel, pan, spark, secs)` | Pancake (`spark` 0), Zed (1) | Six between them, fewer when an FM-1 is short of time (`snd_voices`, never under 3 today) | Takes the quietest voice, free or not; Zed's count for a third, so hers go first. It starts from the level that voice had, and glides to its own place and loudness in 3 ms |
| `snd_bass(note, vel, secs)` | G | One | The same voice goes on. If the last note hadn't ended he slides; if it had, he starts afresh |
| `snd_chord(which, note, vel)`, `which` 0 to 2 | Mr. Pickles | Three | Each of the three slides to its new note. The level is one for all three |
| `snd_rise`, `snd_hush`, `snd_slam`, `snd_beat`, `snd_dive` | The drop, the kick's duck, DIVE | One of each | Starts it over |

- **Who a note is.** The call says it: lead, sparkle, bass or chord. There's no note number to refer to later, because nothing later refers to one: a note's length is known when it starts. A voice that wants a "note off" gets it when `secs` run out.
- **Pitch** is a MIDI note, a whole number: 33 to 89 in the lab's nine places, 0 to 127 allowed. Tuned to A = 440 at 44,100 frames a second. Each lead note is out by up to 4.5 cents, by chance. Slides belong to the voice, not to the music. No bends come in.
- **How hard:** `vel` is 0 to 1, out of 127. An accent is only that: bigger. A chord at 90 of 127 is as loud as chords always were, and goes from 0.4 to 1.3 of that.
- **How long:** `secs` until it lets go. What fades after that is the voice's, as LENGTH and TAIL say. Pancake's gate stays open longer when SOFT is up, or nothing would be heard. A chord has no length: it stays until `snd_chord_off`.
- **Tied or struck again:** G only, by whether the last one was still held. There's no flag for it, or for "accent", as nothing needs one yet.

## Everybody lets go

- After `snd_rest()` no gate is open. PLAY does it.
- Sending somebody to bed starts no more notes; those already sounding end when they were going to.
- Opening another creation, changing place, stopping, bed: in all of them every gate closes and every MIDI note gets its end. All nine places, six ways.
- `snd_silence()` is silence at once, and **the same every time**: from there the same calls give the same sound to the last bit, hiss and tuning included. A new voice has to clear all its own memory there.

## When

- The music thinks in ticks, 24 to a sixteenth, 96 to a beat, and **6 ticks ahead**, so somebody can play early. At most 16 events a tick and 24 waiting; the busiest that hands could make it was 9 and 12.
- A tick is heard at the next multiple of **32 frames, 0.73 ms**. That is the finest anything can be placed. Measured: a beat is within 0.37 ms of its steady place. The step is rounded down, so the tempo is 54 to 86 millionths slow, up to 5 ms a minute: the clock we send is exactly as slow, so nothing drifts apart.
- Within one tick, in the order the music made them. Commands from hands are taken at the start of a block.
- **Over MIDI it is coarser:** a block is 256 frames (5.8 ms), worked out in one go, so its notes leave up to 5.8 ms before our own sound of them, unevenly. Good enough for a synth beside it; not a fact about the FM-1's own sound.
- With a clock from outside, the beat is steered, never jumped, except on Start.

## The knobs

[`app/sound/params.h`](../../app/sound/params.h) says for each: what it is (an amount, a time, a rate, a choice), its range, and whom it touches. `sound.c` takes its ranges from there, and the test turns every knob in every place and listens to who changed.

- All are 0 to 1 at the door, and glide for about 35 ms. Anything not a number is 0.
- **For everybody:** all of them. There are no settings for one note, but `vel` and `pan`.
- **How fast a thing may move:** knobs and the LFO are looked at every 32 frames. SPEED goes from 0.05 to 8 times a second. Anything at the rate of sound is made inside a voice from its own oscillators, and isn't in the table.
- The first four are macros: they push the others about in `controls()`, which writes `eff[]`. A voice reads `eff[]`, never the knobs.
- The household and the sound page both only call `snd_set`. A place's own settings are in `snd_vibe_t`: what no knob shows.

## Room for it

| | |
| --- | --- |
| Rate | 44,100 in every sum. The FM-1's own is nominally 44,117.6: 0.7 cents sharp, for everything alike |
| Memory of one voice | A `voice_t`, cleared by `snd_silence()`. No heap. Long lines (echo, room, swirl) are fixed arrays in the pool |
| Time on an FM-1 | Measured by the FM-1 itself: [testing and measuring](../TESTING.md#does-an-fm-1-keep-up). When a block of sound takes more than 88% of the time there is, the six voices become 5, 4, at least 3 (`app/load.h`) |
| Two cores | The second works out four of the six voices and nothing else. It may only touch those four, its own hiss and its own buffers. If it doesn't answer, the first does the work, and it sounds the same to the last bit |
| Chance | A counter each for the hiss and the tuning. Never the clock, never the music's |

## Not there, on purpose

Voices you can load, a routing page, slots, a file format for sounds. No C struct is ever written out as it is. They'd be guesses until there are two voices worth having.

## What a note is made of

A note is a source, then a body: GROWL, AIR, filter, loudness. Besides the wave there are two more sources, and every knob works on all three.

- **String.** Struck, and it rings; the top goes first. SHAPE is where it's struck and how hard, METAL how stiff the wire is, WIDE a second string beside it, LENGTH and TAIL how it dies, AIR blows on it.
- **Throat.** Sines that bend each other, then a mouth that says the same vowel on every note. There is little in it that the fold can't fold. SHAPE opens the mouth, METAL makes it ring like glass.

In tune with the wave to 2.1 cents, from note 33 to 102.

| Place | Pancake | Zed | G | Chords open to a touch |
| --- | --- | --- | --- | --- |
| BIG ROOM | wave | string | as he was | a little |
| BLACK FUR | throat | as before | has a body | yes |
| RUST CLAWS | wave | string, a stiff wire | has a body, driven | a little |
| SUNBEAM | string | as before | **plucks a string** | most |
| 3 AM | throat | as before | has a body | yes |
| TOY BOX | string | as before | as he was | a little |
| RAINY WINDOW | as she was | string, felt | as he was | no, on purpose |
| LASER POINTER | wave | throat | as he was | yes |
| UNDER THE SOFA | string | throat | as he was | yes |

There is no menu for it, no slot and no new knob. A kind belongs to its place, in `app/vibes.h`.

## Notes and timbre

- SNAP's bite on the filter has its own envelope, shorter than the note: a long note gets a bite too.
- Harder is brighter: in the fold, in the string's blow, in the throat's bend, in G's mouth. One fixed, bounded amount each.
- Pitch wobble (WHERE at the second stop) is each note's own, and arrives over a quarter of a second. At AMOUNT 0 there is none.
- A note that takes over a ringing string, or one of another kind, waits 3 ms while the old one fades.

## TOUCH and WIGGLE

How these pages answer a hand is `app/sound/feel.h`. The released instrument has both of its switches at 2 ("lively"), which is both columns together.

| Knob | | And | Who it's for |
| --- | --- | --- | --- |
| WHERE | Goes over to the next thing in about 35 ms, instead of jumping | | Pancake, Zed |
| AMOUNT, at brightness | A filter that is open already closes a little to make room for the wiggle. Never in RAINY WINDOW | | Pancake, Zed |
| AMOUNT, at pitch | The first half is heard: 11 cents at 30, where it was 6. All the way up is as it was | | Pancake, Zed |
| SPEED | | Each note is at another point of the wiggle. RUST CLAWS and LASER POINTER open fast and close slowly, UNDER THE SOFA the other way; BLACK FUR, SUNBEAM, 3 AM and UNDER THE SOFA wander. Not in RAINY WINDOW | Pancake, Zed |
| LENGTH | Reaches what a place holds on to: down to a pluck below where the place has it, more of it above | | Pancake, in the places that hold |
| SOFT | | The tone opens as the note arrives, and a string is bowed. In RAINY WINDOW the string is bowed and the tone stays | Pancake, Zed |
| SNAP | | With SOFT up, its bite waits for the note | Pancake, Zed |
| BOUNCY, to the right | LENGTH and TAIL get to nothing at the end, not half way | | Everybody who has them |
| DREAMY, to the left | The same for TAIL, SWIRL, ECHO and ROOMY | | Everybody |

TAIL, BRIGHT and FUZZY are as they were. So are G's and the chords' notes, every note, every rule and every MIDI message, the screen, the pages and what a save holds.

### What a change here does to kept creations

A save holds where the knobs are, not how it sounds. So a change to a voice or to a place's hidden sound changes what kept creations sound like, and nothing in the file says so. That has been done on purpose (1.9.0-beta1 for TOUCH and WIGGLE; 1.10.0-beta1 for BIG ROOM, 3 AM and UNDER THE SOFA; 1.10.1-beta1 for RUST CLAWS' chords), each time with the release notes saying where. `python3 tools/lab/steady.py <tag> now` says, sample for sample, which places a change touched.

## One loudspeaker

Wherever left and right are added together (most phones, a browser playing into one speaker), anything whose left is its right upside down cancels. A place's chords are spread by `chord.cross` in `app/vibes.h`: at −1.0 they vanish entirely in mono, and the echo and room, which are fed what the two sides share, never hear them either.

- **TOY BOX** (off the shelf, old creations only) still has `cross` at −1.0: on one speaker its chords are gone while SWIRL is down.
- **RUST CLAWS** had the same and was changed in 1.10.1-beta1: its chords survive one speaker.
- **BLACK FUR** is at −0.5 on purpose: side-heavy, 10 dB down in mono, still there.

`sh tools/audition.sh` makes a page that plays each place in stereo and added to one side (`tools/mono/`), and `tests/mono_test.py` holds the numbers.
