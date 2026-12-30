# Making the band listen, and one sound of its own

The thinking behind the roadmap. For the facts it rests on, see [BASELINE.md](BASELINE.md).

## What to protect

- It plays at once, and nothing you press is wrong.
- Pets do the notes; you do the sound.
- Zed's tidying. Drift that comes home is the reason a tune survives an hour.
- Catch means caught: exactly this, until you let go.
- Knobs only move when you move them. Nothing is lost by accident.
- The same seed always gives the same tune. The music can be tested without ears.
- One thing explains itself everywhere: GLO.

## What's missing, and what the player feels

| Limitation | What the player notices |
| --- | --- |
| Yarn is echoed and then forgotten | "I can add notes, but they don't care that I did" |
| The hook never develops | After a few minutes it's a loop with fidgets |
| Song parts change who plays, never what | The big part is the same tune, louder |
| G only plays the root | Chords change underneath with nothing pulling towards them |
| Eight bars of the same four chords | It never goes anywhere, so it never comes back |
| No phrase ever stops to breathe | Always pleasant, rarely tense |
| You can catch now, but not a moment ago | The best bit has gone by the time you reach SEQ |

More randomness would make every one of these worse. The hook has plenty of change and no **reasons** for it.

## Four ideas to build the engine on

### 1. Home is a theme, not just a safe place

`home[]` already holds the tune as it should be. Today it's only used to undo mischief. Treat it as the theme and let each part of the song play a **version** of it, worked out from the theme each time, never by changing it:

| Part | Version |
| --- | --- |
| Waking up, finding their feet | The theme, thinner |
| Everybody | The theme |
| A breather | A fragment of it: its first half, asked twice |
| Zoomies | Its answer: moved by a step or two, or upside down around home |
| Just the cats | The rhythm kept, the notes simpler |
| Settling down | The theme, plain, ending on home |

Rules: at most a third of the sounding steps differ from the theme, the ones that differ stay the same for the whole part, and the theme returns whole at least once in 44 bars. The one-third limit is borrowed as a **principle** from FM1 Dark's documents and is a starting guess, to be tuned by ear.

Because the version is a calculation from the theme, the part and the seed, it costs no saved bytes, repeats exactly, and leaves the boys' mischief and Zed's tidying working as they do now.

### 2. A reply has four personalities

A phrase is what you threw before you stopped. Then someone answers:

| Who | How they'd answer |
| --- | --- |
| **Pancake** | Straight away and delighted: your rhythm, a step higher, ending on home |
| **Zed** | The same notes, tidied: on the beat, in order, softly, high up. Only when ZOOMIES is low |
| **G** | One low note, late. That was his answer |
| **Mr. Pickles** | Asleep. Awake, during the drop: all of it, twice as fast |

Start with Pancake alone. The others are jokes that land only once the basic exchange is musical.

### 3. Harmony with somewhere to go

Tension needs three small things: a bass note that leans into the next chord, a chord that now and then isn't the usual one, and a return. In that order. The first two bars of a chord cycle should stay predictable so the surprise in the seventh means something.

### 4. Silence is a part

The longest gap Pancake left in 16 bars averaged 6 sixteenths. A phrase that stops early makes room for Zed, for an answer, or for you. Fewer notes also give the processor less to do, though that's a side effect and hasn't been measured.

## Compatibility, once

Ideas that change how a saved creation plays should arrive **together**, behind one number:

- Add an "engine" byte to the creation and raise `SAVE_VERSION` to 2.
- Version 1 creations read as engine 0, which plays as today, note for note. The old paths stay.
- A new tune (ARP) or a clean slate gets engine 1. Opening an old creation never upgrades it.
- A creation still on engine 0 goes on being written as version 1, so older FM-1s and links keep working.
- One release with one format change is much kinder than five.

Two features avoid this entirely: answers that are **thrown as yarn**, and catching an earlier moment.

## Three signature effects

What would make a stranger ask "what was that?" The test isn't strangeness. It should make the music's own behaviour audible.

### A. Put It Back *(recommended)*

**What you hear.** When Zed puts a note back where it belongs, the last half-second of the room is sucked backwards into it. A soft reversed swell that lands exactly on the note she repaired. The livelier the boys, the more she repairs.

**How it works.**

```
Zed decides (swat, every half bar)
   └─ she picks a stitch to put back, and knows its step
        └─ find when that step next sounds: T
             └─ T minus the swell's length: remember where the echo buffer is
                  ├─ read it BACKWARDS from there, with a rising volume, low notes removed
                  └─ at T: stop, and the repaired note plays
```

It reads the echo's existing memory, which is always being written, even with ECHO at nothing. The buffer holds one second. Reading backwards while the writing goes forwards uses twice the swell's length, so half a second is the most, at any tempo.

| | |
| --- | --- |
| Smallest version | One mono swell at a time. No new knob: its level follows ECHO, so a dry sound stays dry |
| Later | HOLD REC to call it for the next bar line. That hold is free, but REC's tap starts the drop on the way down, so this needs care |
| On screen | Zed walks to the stitch while the thread between them winds in. The words: "Zed put it back" |
| Expected cost | **Unknown.** By reading the code: one more read of a buffer in ordinary memory and an envelope, at half rate, on the first core. No new large buffer. Measure it |
| Would fail if | It sounds like a stock reversed reverb; it blurs a fast tune; or it happens so often that it stops meaning anything |
| Change to the engine | Zed must choose a moment **ahead** of the note. Today `tidy()` repairs at once. So the event needs a "due at" time, and the repair takes place there |
| Give up when | Listeners can't tell it from random swells when the timing is shuffled |

Why this one: the sound happens **because** of something in the music, it's hers, and the ingredients are already in memory. I found nothing like it among the 25 firmwares I read. Reversed echoes themselves are old, and I didn't search effects in general, so I make no claim that it's new.

### B. The Long Thread

**What you hear.** Yarn you throw trails repeats that aren't copies: each one climbs or falls through the scale, and lands on whatever the chord is by then.

**How it works.** At note level: each repeat is a new event worked out from the last. Played by the ordinary voices, sent as MIDI, and caught like any note.

**Cost and risk.** No audio cost beyond more notes, but there are only 6 voices and at most 3 notes start together. In a busy vibe it would steal from the tune. Note echoes that change pitch are well known. **Best treated as a later flavour of the answering idea, not a separate effect.**

### C. The Draught

**What you hear.** When Mr. Pickles runs, he leaves doors open: the room grows and darkens as he crosses the screen one way, and closes as he comes back.

**How it works.** His place in his lap steers the room's decay and brightness, gliding.

**Cost and risk.** Little new sound to compute, but reverb settings moved while it rings can click or bend in pitch, and DIVE, DREAMY and the drop already do nearby things. Pretty, and the least surprising. **Hold.**

### Before or after the engine?

**The engine comes first.** Put It Back is only as good as the reason for it: with development in place, Zed is bringing back a theme the listener knows, and the swell means something. It's ninth on the roadmap for that reason and because its cost is unknown, not because it's the least interesting.
