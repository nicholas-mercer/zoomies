# The next five

31 December 2026, from `main` at `2c6a660` (1.7.1-beta1). Five outcomes, in order. Not five versions, and no dates. The first four are built, the fourth on the computer only; the last is here so that it can be said no to early.

| | For whoever plays it | State |
| --- | --- | --- |
| 1 | It does what it says, in real hands | [Built and tested in the simulator](acceptance/README.md). In 1.7.2-beta1. "Working on device", and no details yet |
| 2 | What you kept is there, or you're told | [Built and tested in the simulator](box-integrity/README.md). In 1.7.2-beta1 |
| 3 | PAWS ON in time with the music | [Built and tested in the simulator](paws-in-time/README.md). In 1.8.0-beta1, behind FX. Nobody has compared them by ear yet |
| 4 | It gets on with your other gear | [One pet to another synth, a MIDI file, and the five ways written down](design-by-playing/EXTERNAL.md). In the Workbench, so no new firmware. Tested with made-up ports; no real synth or DAW yet |
| 5 | Every place worth the visit | One round done: [WIGGLE and TOUCH](movement-and-touch/README.md), chosen by ear. In 1.9.0-beta1. Then [three places, two gestures and sound recipes](character-and-performance/README.md), in 1.10.0-beta1 before anybody listened. Then, with no new sound: [what one loudspeaker loses, hearing a shelf sound first, and a recorder test to rely on](trust-and-share/README.md), which also says what comes next and in what order. He listened: RUST CLAWS' chords now survive one loudspeaker in 1.10.1-beta1, and two shelf sketches are kept. The rest is a proposal. In 1.11.0-beta1, on his word that the test build ran fine on his FM-1: [a sound goes on and the tune plays on, and one sound to come back to](explore/README.md). In 1.12.0-beta1, on his word that it works on his FM-1 and before anybody had listened to it: [room for the tune, and a finish](little-performance/README.md) |

## 1. It plays reliably in real hands

- **Needs:** nothing new. Tests, Workbench, recorder and the exercise for newcomers were all there.
- **Done when:** the owner's ten minutes have a result with a version in it, three newcomers have done the exercise, and whatever went wrong and could be made to happen again has a test.
- **Risk:** small. One defect was mended: HOME could do another thing than it said. Sound and saves are the same.
- **Only people can tell:** reading at arm's length, the feel of a quarter of a second, clicks, load on an FM-1 with all four paws.
- **Not in it:** new timing for HOME, another page, another look.

## 2. What you kept can be trusted

- **Needs:** nothing for what is built. The rest needs fm1-base to say whether a save is absent, damaged, or an older copy.
- **Done when:** a box that can't be read is never called empty or written over by itself, and no backup is called complete unless it is. For one more step: a box packed, the FM-1 off and on, a backup, and one box put back, on a real one with each memory chip.
- **Risk:** the format is the same. Two numbers were added for computers; older ones work on. Going back to 1.7.1-beta1 brings back the old behaviour.
- **Only the owner can tell:** what a real FM-1 reads.
- **Not in it:** mending a damaged box, putting back a whole zip, a new format.

## 3. PAWS ON in time

- **There is:** four gestures over effects that exist, each easing in and out by itself (`snd_lean` in `app/sound/sound.c`). PUMP already ducks on the beat; the other three don't know where it is.
- **Try:** two at most, such as a swell that arrives on the next bar and an echo thrown on the beat, as `lean_test wav` files first, beside the four there are.
- **Needs:** 1, so that we know the four are understood and what they cost on an FM-1.
- **Done when:** the owner, listening without knowing which is which, picks a timed one over a free one. If not, they go out again. (On 31 December 2026 the owner chose to put them out first, switched off, and judge them on real FM-1s.) Letting go is still always safe, and nothing waits for a beat unless asked to.
- **Risk:** saves aren't touched. Two in RUST CLAWS, which was at 78 to 80% before PAWS ON existed.
- **Not in it:** another effect, a page of settings, a fifth group of keys.

## 4. A partner for other instruments

- **There is:** a channel for everyone and a clock over USB, notes and clock in, the pets' own echoes turned away, and no note left on after a cable is pulled (`app/play.h`, `tests/midi_test.c`). A DAW can record the notes. The Workbench hands one pet on to another synth, or writes all four to a MIDI file.
- **First:** five setups written down and tried: DAW records, DAW leads, drum machine leads, a keyboard in, another synth out. For each: start, stop, note lengths, overlaps, a change of source, the cable out.
- **Needs:** the owner's gear. The simulator knows the messages, not what a DAW makes of them.
- **Done when:** each has a result, and each fault a test in `midi_test.c`. An export only if somebody was stuck without one.
- **Risk:** what goes out may already be in somebody's song: channels and notes stay as they are.
- **Not in it:** bends. A bend is for a whole channel, so it would detune notes nobody meant. It needs its own rules first: which channel, how many notes, who owns the bend.

## 5. Every place worth the visit

- **There is:** nine places, a lab that measures every knob (`tools/lab/`), and a list of [what does little](sonic-character/SOUND.md), such as BRIGHT's last quarter in three places.
- **First:** a listening round over the weakest knobs. Then two or three small experiments, not more.
- **Needs:** ears, and for anything that costs, load read on an FM-1.
- **Done when:** the owner prefers the new one without knowing which it is, and the other places haven't changed by a sample (`steady.py`).
- **Risk:** a kept creation could sound different. That is a decision for the owner each time, never a side effect.
- **Not in it:** a new engine, or filling silences that are meant.

## What next

**The ten minutes on an FM-1, before anything new is built.** It costs no code, and it decides whether 3 is worth starting. While that waits, the best piece of work is the missing answer in 2: ask fm1-base for a load that says absent, damaged or older. It's the one hole left where a box can go missing without a word.

Three older proposals still wait for a yes or no: [undo for SEQ, one TANGLE for all, notes turned away](playing-clarity/PROPOSALS.md).
