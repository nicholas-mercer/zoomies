# What a voice has to do

For whoever makes the next sound. It is what the code does today, tried by [`tests/contract_test.c`](../../tests/contract_test.c) and [the lab](LAB.md), and what is deliberately not there.
The door is [`app/sound/sound.h`](../../app/sound/sound.h), 20-odd calls. Nothing in `music/` or `play.h` knows what is behind it: [`tools/lab/plain_voice.c`](../../tools/lab/plain_voice.c) is a whole other sound, a sine a note, that the same music plays without a change.

**Since then** ([sonic character](../sonic-character/SOUND.md)): a note can be a wave, a string or a throat, by place. The calls are the same. A note that takes over a string, or another kind, waits 3 ms while the old one fades. Of the list at the end, 1, 2 and 4 are done.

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

- After `snd_rest()` no gate is open. PLAY does it. (Until this sprint it left the six voices holding: a long note went on after everybody had stopped.)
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
| What's left on the FM-1 | [LEADS.md](LEADS.md#memory): 50 KB of RAM, 130 KB of pool, as the build counts it |
| Time left | **Not known.** Nobody has measured this engine on an FM-1 |
| Two cores | The second works out four of the six voices and nothing else. It may only touch those four, its own hiss and its own buffers. If it doesn't answer, the first does the work, and it sounds the same to the last bit |
| Chance | A counter each for the hiss and the tuning. Never the clock, never the music's |

## Not there, on purpose

Voices you can load, a routing page, slots, a file format for sounds. No C struct is ever written out as it is. They'd be guesses until there are two voices worth having.

## Four voices, said in this language

Nothing here is built; it shows that the calls are enough, and where they aren't.

| | From the music | From the knobs there are | Missing |
| --- | --- | --- | --- |
| **Plucked** (a string: a burst into a short line) | `note`: the line's length. `vel`: how hard and how bright. `secs`: when a finger damps it | SNAP the pluck, BRIGHT and LENGTH how long it rings, TAIL the damping, SHAPE where it's plucked | A line of 1,337 frames for the lowest note, 33 Hz: 5.3 KB a voice as floats. The pool has it |
| **Blown or bowed** (stays while held) | `secs` is the breath | SOFT, AIR, SPEED and AMOUNT as vibrato, GROWL as pressure | Nothing. `hold` in `snd_vibe_t` is this already |
| **Bass** with a body | The slide, by whether the last note was held | SQUELCH, GRIT, SNAP | An accent of its own, if one is wanted: today only `vel` |
| **Ringing** (a bar, a bowl: a few tuned resonators) | One strike. `secs` may be ignored if TAIL is long | METAL how far the partials are from whole numbers, LENGTH, BRIGHT | A voice taken over while it rings has to fade first: it can't glide to another note. 3 ms, as now |

## The next round: cheap things to try, in this order

Each on this computer only, against the voice there is, as a second `.c` file behind the same door.

1. **GROWL folds back.** Steady notes with GROWL at 60 have noise 45 dB down at middle C and 32 dB down at the top; without it 72 and 39. That is a likely part of "8-bit", and it can be measured before and after. Try twice the rate inside the fold only.
2. **A plucked voice for Pancake,** in one place (TOY BOX or SUNBEAM).
3. **Ringing for Zed,** instead of the pair of sines METAL is.
4. **Chords that open with how hard they're struck,** not only louder.

For each: the lab's quick run must find nothing wrong, `contract_test` must hold, and three clips against today's voice at the same loudness go to the only judge there is.
Before any of them goes further than that, an evening of [measuring](../implementation/FM1-MEASURING.md) with *this* engine: without it nobody knows what there is to spend.
