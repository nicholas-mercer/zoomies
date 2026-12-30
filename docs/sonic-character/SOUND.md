# Sonic character: what was wrong, what was built, what the knobs do

**Whoever built this can't hear it.** Figures come from this computer: `tools/lab/lab.py`, `fold.py`, `strings.py`, `cost.sh`, `same.py`. What a voice owes the music is still [the contract](../design-by-playing/SOUND.md), and it holds.

## What the reading gave

The reference's manual describes a voice whose oscillators are simple and low in harmonics, and get their colour afterwards: one bends the other, a folder and a filter sit beside each other, and one envelope moves the colour while another moves the loudness. Three things were taken from it, as ideas:

1. Fold what is round. Folding a saw folds its edge, and an edge can't be folded cleanly at 44,100.
2. Colour and loudness have envelopes of their own.
3. How hard a note is played moves its colour, not only its level.

Open sources read for how others do it, all MIT: the string, the oscillator and the resonators of Eurorack modules by Émilie Gillet (`pichenettes/eurorack`). LEAF's `leaf-physical.c` was read too; no licence is visible in that file. **No code was copied from any of them**, so there is no notice to carry. The string is the well-known plucked line, written here from its equations.

## Faults, measured and mended

| Fault in 1.4.0-beta1 | Then | Now | Still a matter of taste |
| --- | --- | --- | --- |
| GROWL at 60 folds energy back to places that are on no multiple of the note ([how that is known](#what-astray-means)). Notes 48, 72, 96 | -50, -41, -34 dB | -86, -60, -41 dB | Whether it still snarls: brightness was held to 1.4's |
| GROWL at 100, the same notes | -46, -34, -23 dB | -80, -46, -26 dB | At the very top it is hardly better |
| SHAPE near 80 took the note itself away: saw and square were opposite ways up | -38 dB | about -15 dB | SHAPE 65 to 90 is fuller than you know it |
| SOFT all the way up cost loudness: the note died away while it was still arriving | -17.7 to -19.9 dB | -13.9 to -16.2 dB | Slow notes stand further forward |
| FUZZY's left half did nothing in eight of nine places | 0.0 dB | 1.2 to 7.3 dB a band | Is left "smooth" enough to be worth turning to? |
| The LFO stood still for half its turn when the knob it moves was at an end | | It has room there | |

Twice the rate inside the fold was tried against folding only the round part. It gained 3 to 7 dB and costs more; the round part gained 6 to 10 at GROWL 60.

### What "astray" means

It is the energy that is on no whole multiple of the note, against all of it. That is all it is. It is **not** "out of key": the seventh harmonic is in no scale and is not astray, and a bell's partials are astray and are not a fault. By itself it can't tell folding back from a sideband, hiss, a drifting pitch, or the measure's own leakage.

It can be read as folding back only where everything else is ruled out, and for GROWL it is:

- The note is steady: no METAL, AIR, WIDE, CHONK, SNAP, wiggle or echo. A steady wave through any fixed curve has whole multiples and nothing else, so what is left over was made by the sample rate.
- `fold.py` does the same sum at 16 times the rate and brings it down carefully: that is astray by -95 dB or less at every note tried. So the measure's own floor is far below what was found.
- A pitch that drifts by some cents doesn't show: the window is one second and what lies within 12 Hz of a multiple counts as on it.

Outside that test it means nothing. Pancake in 3 AM reads -15 dB astray as it comes and -73 with CHONK at 0: that was the octave below, put there on purpose. And how much of the -41 dB at the top anybody hears is not known: nobody has listened.

## Two new things a note can be made of

A note has always been a source, then a body: GROWL, AIR, filter, loudness. A new kind is only a new source, so every knob still works on it.

- **String.** Struck, and it rings; the top goes first. SHAPE is where it's struck and how hard, METAL how stiff the wire is, WIDE a second string beside it, LENGTH and TAIL how it dies, AIR blows on it.
- **Throat.** Sines that bend each other, then a mouth that says the same vowel on every note. There is little in it that the fold can't fold. SHAPE opens the mouth, METAL makes it ring like glass.

In tune with the wave to 2.1 cents, from note 33 to 102. Up high: [below](#strings-high-up).

| Place | Pancake | Zed | G | Chords open to a touch |
| --- | --- | --- | --- | --- |
| BIG ROOM | wave | string | as he was | a little |
| BLACK FUR | throat | as before | has a body | yes |
| RUST CLAWS | wave | string, a stiff wire | has a body, driven | a little |
| SUNBEAM | string | as before | **plucks a string** | most |
| 3 AM | throat | as before | has a body | yes |
| TOY BOX | string | as before | as he was | a little |
| RAINY WINDOW | as she was | string, felt | as he was | no: its patience was approved |
| LASER POINTER | wave | throat | as he was | yes |
| UNDER THE SOFA | string | throat | as he was | yes |

There is no menu for it, no slot and no new knob. A kind belongs to its place, in `app/vibes.h`.

## Notes and timbre

- SNAP's bite on the filter has its own envelope, shorter than the note: a long note gets a bite too.
- Harder is brighter: in the fold, in the string's blow, in the throat's bend, in G's mouth. One fixed, bounded amount each.
- Pitch wobble (WHERE at the second stop) is each note's own, and arrives over a quarter of a second. At AMOUNT 0 there is none.
- A note that takes over a ringing string, or one of another kind, waits 3 ms while the old one fades.

## Do the four big knobs do something all the way round?

How much each quarter of a turn moves the spectrum, in dB a band. Pancake alone, dry.

| Place | BRIGHT, 1.4 | BRIGHT, now | FUZZY, 1.4 | FUZZY, now |
| --- | --- | --- | --- | --- |
| BIG ROOM | 7.1 5.6 2.8 0.3 | 7.1 5.6 2.9 0.3 | 0.0 1.7 3.8 1.8 | 5.8 9.0 4.3 1.5 |
| BLACK FUR | 9.3 6.7 5.3 3.3 | 10.5 6.4 3.5 1.2 | 0.0 5.4 6.3 2.4 | 3.0 7.9 7.2 5.2 |
| RUST CLAWS | 7.8 7.0 2.1 0.4 | 8.6 8.0 2.2 1.0 | 2.9 8.2 4.8 2.8 | 7.3 12.7 4.4 2.6 |
| SUNBEAM | 5.8 2.1 0.5 0.1 | 8.0 5.0 2.7 1.2 | 0.0 0.3 7.3 5.9 | 2.8 2.6 8.9 5.4 |
| 3 AM | 7.7 5.7 3.2 0.6 | 7.0 3.5 1.9 0.6 | 0.0 2.2 4.1 2.5 | 4.6 5.2 4.8 4.1 |
| TOY BOX | 8.6 4.3 1.0 0.0 | 7.3 3.9 1.5 0.0 | 0.0 0.0 4.3 2.7 | 2.2 3.0 7.9 4.7 |
| RAINY WINDOW | 15.2 6.0 3.3 1.8 | 15.2 6.0 3.3 1.8 | 0.0 0.0 6.1 6.9 | 1.9 1.6 7.3 9.0 |
| LASER POINTER | 8.2 6.5 4.0 1.6 | 7.6 6.2 3.9 1.5 | 0.0 3.5 5.4 1.5 | 7.1 11.1 5.6 1.0 |
| UNDER THE SOFA | 5.2 3.1 0.7 0.1 | 9.7 5.6 2.5 1.5 | 0.1 3.5 5.3 4.5 | 1.2 7.4 8.1 3.5 |

**BRIGHT's last quarter** does next to nothing in BIG ROOM, 3 AM and TOY BOX, and that is no fault of the knob's. Past 85, each band moves by less than 0.5 dB. In 3 AM what is above 5 kHz is 43 dB down and there is no more of it to let through; in BIG ROOM and TOY BOX the filter is also as open as it goes, 14 kHz. Spreading the knob differently would change how it feels in all nine places, RAINY WINDOW too. One idea was made to be heard (`tools/listen/bright_opens.py`): in 3 AM the last third opens the throat itself. It adds 1 dB above 2 kHz and 7 above 5, and 0.4 to the level. It is in no build.

## Strings, high up

The music never asks for more than note 103 (`fold_note` in `music.c`, as in 1.4), and as the places come it stays under 90. With the octave up it goes further.

A string is a line read between its frames, and reading through four points loses a little of the top each time round, more or less by where the note happens to fall. At note 100 that is 2,600 times a second. Read through six points when the line is shorter than 48 frames (note 82 and up):

| Pancake in SUNBEAM, second partial over a second | 88 | 93 | 96 | 98 | 100 | 103 |
| --- | --- | --- | --- | --- | --- | --- |
| `710e6ed` | -12 | -9 | -24 | -30 | -42 | -42 dB |
| `3f3f4cf` | -10 | -8 | -11 | -12 | -16 | -18 dB |

Pitch is the same (-3.4 cents, the note's own drift). The level is up by 1 to 2 dB from note 96. High strings do have fewer partials than low ones, and always will: 7 fit under half the rate at note 103, and 84 at 60.

## SUNBEAM and BOUNCY

Dry, LUFS and peak, BOUNCY 0, 50, 100. Every step between is even; the one kink is half a dB, in G at 65.

| | 1.4.0-beta1 | Now |
| --- | --- | --- |
| Pancake | -12.4, -17.3, -23.7 | -15.7, -18.3, -20.9 |
| G | -22.5, -22.5, -22.5, peak -16.5 | -22.0, -24.7, -27.8, peak -12.2 to -14.6 |
| A whole mix | -13.1, -17.6, -21.5 | -14.6, -17.9, -23.1 |

G lost body and kept his strike: his peak is still 2 dB over 1.4's at the far right. Cut below 280 Hz, as a very small speaker would, he is 4 dB louder than in 1.4 with BOUNCY in the middle. Nothing evens this out by itself, on purpose: that would undo what the knob is for.

## What it costs

`sh tools/lab/cost.sh`: microseconds for 256 frames on this computer, median and most, the same notes in each build. **It compares builds. It says nothing certain about an FM-1.** "Two cores" is an estimate: the longer of the first core's own work and the second's four voices, then the effects.

| | Second core's four voices: 1.4 | `710e6ed` | `3f3f4cf` | Two cores: 1.4 | `710e6ed` | `3f3f4cf` |
| --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM | 21, 23 | 21, 22 | 21, 22 | 28, 29 | 28, 28 | 28, 28 |
| BLACK FUR | 52, 53 | 73, 73 | 73, 73 | 59, 59 | 79, 80 | 79, 80 |
| RUST CLAWS | 52, 53 | 33, 34 | 34, 35 | 58, 59 | 40, 40 | 40, 41 |
| SUNBEAM | 34, 34 | 23, 24 | 24, 25 | 41, 41 | 30, 31 | 31, 32 |
| **3 AM** | 29, 29 | 54, 64 | 54, 65 | **35, 36** | 60, 71 | **60, 71** |
| TOY BOX | 28, 29 | 21, 22 | 21, 22 | 33, 34 | 26, 27 | 26, 27 |
| RAINY WINDOW | 25, 25 | 23, 25 | 23, 26 | 30, 31 | 28, 30 | 29, 31 |
| LASER POINTER | 44, 45 | 39, 40 | 39, 40 | 50, 51 | 45, 46 | 45, 46 |
| UNDER THE SOFA | 53, 54 | 30, 37 | 30, 37 | 60, 61 | 36, 43 | 37, 43 |
| 3 AM, six throats, everything up | 55, 55 | 73, 74 | 73, 73 | 61, 62 | 79, 81 | 79, 80 |
| SUNBEAM, six low strings, up | 54, 57 | 33, 35 | 34, 35 | 61, 64 | 40, 42 | 40, 44 |

- **3 AM costs more than was said before.** All of it on one core is some 55% more than in 1.4, and the part the other core waits for doubles when all six are Pancake's. The first report said 40 to 50%.
- Even so its worst is a third over the worst 1.4 could already be asked for here (61). Whether *that* fits an FM-1 was never measured either.
- **Where it goes:** a throat with WIDE up is nine sines a sample: three for each of two copies, one for METAL, one for each mouth. A string is a few sums and seven reads of memory. On the FM-1 a sine is one instruction of about 16 cycles, by the base's notes; nine of them for four voices would be some 7% of the second core. That is arithmetic, not a measurement, and leaves out everything else.
- **Tried and thrown away,** both the same to the last bit in 99 renders: working out Zed once instead of once an ear (0 to 4%, nothing in 3 AM), and keeping the throat's phases out of memory (nothing).
- **Stack,** as this computer's compiler lays it out: `voices()` 672 bytes in 1.4, 704 now; `snd_render()` 448 and 496. The second core has 2,816. The FM-1's own figure comes from the measuring build.
