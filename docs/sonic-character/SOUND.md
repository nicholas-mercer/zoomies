# Sonic character: what was wrong, what was built, what the knobs do

**Whoever built this can't hear it.** Figures come from this computer: `tools/lab/lab.py`, `tools/lab/fold.py`, `tools/lab/voices.c`. What a voice owes the music is still [the contract](../design-by-playing/SOUND.md), and it holds.

## What the reading gave

The reference's manual describes a voice whose oscillators are simple and low in harmonics, and get their colour afterwards: one bends the other, a folder and a filter sit beside each other, and one envelope moves the colour while another moves the loudness. Three things were taken from it, as ideas:

1. Fold what is round. Folding a saw folds its edge, and an edge can't be folded cleanly at 44,100.
2. Colour and loudness have envelopes of their own.
3. How hard a note is played moves its colour, not only its level.

Open sources read for how others do it, all MIT: the string, the oscillator and the resonators of Eurorack modules by Émilie Gillet (`pichenettes/eurorack`). LEAF's `leaf-physical.c` was read too; no licence is visible in that file. **No code was copied from any of them**, so there is no notice to carry. The string is the well-known plucked line, written here from its equations.

## Faults, measured and mended

| Fault in 1.4.0-beta1 | Then | Now | Still a matter of taste |
| --- | --- | --- | --- |
| GROWL at 60 puts noise under the note that is in no key. Notes 48, 72, 96 | -50, -41, -34 dB | -86, -60, -41 dB | Whether it still snarls: brightness was held to 1.4's |
| GROWL at 100, the same notes | -46, -34, -23 dB | -80, -46, -26 dB | At the very top it is hardly better |
| SHAPE near 80 took the note itself away: saw and square were opposite ways up | -38 dB | about -15 dB | SHAPE 65 to 90 is fuller than you know it |
| SOFT all the way up cost loudness: the note died away while it was still arriving | -17.7 to -19.9 dB | -13.9 to -16.2 dB | Slow notes stand further forward |
| FUZZY's left half did nothing in eight of nine places | 0.0 dB | 1.2 to 7.3 dB a band | Is left "smooth" enough to be worth turning to? |
| The LFO stood still for half its turn when the knob it moves was at an end | | It has room there | |

Twice the rate inside the fold was tried against folding only the round part. It gained 3 to 7 dB and costs more; the round part gained 6 to 10 at GROWL 60.

## Two new things a note can be made of

A note has always been a source, then a body: GROWL, AIR, filter, loudness. A new kind is only a new source, so every knob still works on it.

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

**Not mended:** BRIGHT's last quarter still does almost nothing in BIG ROOM, 3 AM and TOY BOX. The filter is already open there. BOUNCY and DREAMY move about as much as they did.

## What it costs

Six voices, a block of 256 frames, this computer, one core, microseconds. It compares; only an FM-1 says how full an FM-1 is.

| | 1.4.0-beta1 | Now |
| --- | --- | --- |
| Six waves, everything up | 88 | 71 |
| Six strings, everything up | | 58 |
| Six throats, everything up | | 114 |
| The nine places as they are | 42 81 83 53 52 50 46 71 82 | 39 83 59 46 77 40 41 60 57 |

Two places cost more: 3 AM by half, BLACK FUR by a little. Both are throats. The FM-1 has one instruction for a sine and a cosine, so it should do better there than this computer. Should: not measured.
