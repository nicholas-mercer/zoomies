# What next

*The pets start a tune. You make it yours.*

31 December 2026, from `main` at `a05e109` (1.8.1-beta1). This is the only current roadmap. Five steps, in order: not five versions, and no dates. What it rests on, with the places in the code: [EVIDENCE.md](roadmap/EVIDENCE.md).

| | For whoever plays it | Where | Waits for |
| --- | --- | --- | --- |
| **1** | [I hear that it's mine](roadmap/1-HEAR-THAT-ITS-YOURS.md) | Instrument | Nothing to begin; the owner's ears to finish |
| **2** | [I can take the sound with me](roadmap/2-TAKE-THE-SOUND-WITH-YOU.md) | Website | A yes from the owner |
| 3 | I can try things and get back | Words first, then perhaps HOME | Five first turns, watched |
| 4 | I can make it go somewhere, and end | Instrument | 1, and people who came back |
| 5 | A knob tells me what I'm hearing | Words and tables | Listening, and what people reached for |

**Now:** 1 and 2. They touch different files and can go side by side. **Later:** 3 to 5, and each may be dropped by what people do.

## Why 1 comes first

> **Since this was written:** the first half of step 1 is out, in 1.8.2-beta1. A thrown note is due again two bars later, whenever you pressed the key; [what can still keep it quiet](first-return/README.md#what-it-promises). The other half, whether you can tell that it's yours, waits for the owner's ears. The numbers below are from before.

A white key sounds at once, and that works. But in **72 of 100** presses its first return is missing. The ball bounces for most of a bar, then there are about three bars, six seconds, where a ring hangs on the screen and nothing sounds. Pancake's answer is whole, but your own phrase came back whole only 18 times in 100. It is the promise itself, and it was measured, not guessed. Whoever watches a beginner before this is mended learns about a defect.

When it does come back it has the tune's own voice at the tune's own loudness. Whether anyone can hear that it's theirs, **nobody knows**. That half needs ears.

## The steps

### 1. I hear that it's mine

- **Before:** you press, it sounds, and then it's mostly gone for six seconds. **After:** it's due back two bars later, with [few exceptions](first-return/README.md#what-it-promises), and you can tell.
- **There already:** yarn, rings, "you", Pancake's answer, a tune learned from you. Pointing at them more clearly isn't enough: a ring over silence says the wrong thing.
- **Smallest slice:** the first return, mended. Then at most two ways for a return to stand out, compared blind.
- **Concepts, buttons, pages:** none.
- **Done when:** a press at any moment is due two bars on, and the owner picks out their own notes with the screen covered. **Stop when** the two ways are no easier to pick out than the mended one alone: then only the mending ships.
- **The owner decides:** which of them, if any.

### 2. I can take the sound with me

- **Before:** a link or a file opens in Zoomies only. **After:** "Save the last two minutes" gives a sound file that plays anywhere.
- **There already:** links, files, boxes, MIDI. None can be played to somebody who hasn't got Zoomies open.
- **Smallest slice:** one button in *Keep and share*, for the browser version. On an FM-1: a paragraph about recording it over USB, once somebody has tried it.
- **Concepts:** one, that a sound file is what you heard, and a creation is something you can go on playing. **Buttons:** one, on the website. **Pages:** none.
- **Done when:** the file is what the instrument played, turned into 16 bits [in one written-down way](roadmap/2-TAKE-THE-SOUND-WITH-YOU.md#what-the-file-is) and nothing else. **Stop when** it makes the sound stutter on an ordinary computer or phone.
- **The owner decides:** whether the page may keep the last two minutes in memory from the moment it's switched on. My advice is yes: you only know it was good afterwards.

### 3. I can try things and get back

- **The problem:** HOME takes back your notes and big changes, not a knob you turned, SEQ, or a pet sent to bed. Two versions *can* be compared already (keep one in a box, open it, then hold HOME back and forth), and nothing says so.
- **First:** two sentences in the manual, and watching whether people want it at all. Then one decision about what HOME takes back, which includes [the older proposal for SEQ](playing-clarity/PROPOSALS.md).
- **Not in it:** a history to scroll, a second slot, another button.
- **Goes on if** anybody watched says a sound they liked is gone for good, or two of the five were afraid of losing something. **Risk:** HOME has been made clear with much work; every new thing it does is one more to say.

### 4. I can make it go somewhere, and end

- **The problem:** there is calm, chaos, catching, bed, PAWS ON and Mr. Pickles, which is enough for a beginning and a middle. PLAY stops everything at once. Nothing makes an *ending*.
- **First:** no code. The owner plays two minutes with a beginning and an end on what there is, and writes down where it wouldn't go.
- **Perhaps then:** PLAY pressed while Mr. Pickles is on his way means "land, and stop there". PLAY alone must go on stopping at once.
- **Not in it:** scenes, a song page, more tracks, drums.
- **Goes on if** somebody who came back for a second turn wants to finish something. **Drop it if** the ending can't be found without being told.

### 5. A knob tells me what I'm hearing

- **The problem:** some knobs do little in some places, and then the lesson is that knobs do nothing. Known: BRIGHT's last quarter in three places. Suspected, from a rough measure: WIDE and CHONK in their upper half, METAL's lower half in TOY BOX.
- **First:** measure width and movement properly, then listen. Mend at most two, where they are weakest. Extend the "Now: ..." lines GLO already has, instead of adding a teaching mode.
- **Risk:** a changed curve changes kept creations. That is the owner's decision every time, never a side effect.
- **Goes on if** people turn a knob, hear nothing, and stop turning.

### What each adds, touches and rests on

| | New to learn, press or find | Source | Saves and load | Shown by |
| --- | --- | --- | --- | --- |
| 1 | Nothing | `music.c`, `room.h` | Neither changes | A new test that fails without it; blind listening; an FM-1 |
| 2 | One idea, one button on the website | `app/web/emu/`, `site/` | Neither; in the browser about 21 MB, and three times that while saving | A test of every 16-bit number; three browsers, a phone |
| 3 | Nothing new to press; HOME takes back more | `turn()`, `undo()` in `app.c` | No format change; undo's one slot is in RAM | `undo.txt`, `recovery.txt`; the exercise |
| 4 | One thing PLAY does while the dog is coming | `play()`, `charge()` in `app.c`; `music.c` | No format change; a landing must cost no more than today's drop | On the beat, with every clock; people |
| 5 | Nothing | `vibes.h`, `sound.c`, `note_of()` | **May change kept creations.** Load read on an FM-1 if sound is added | The lab's knob table; blind listening |

## Between the steps

| | When | What it decides |
| --- | --- | --- |
| [The first two turns, watched](beta/WATCHING.md) | Now, with what is out | Whether the exercise works, and what gets in the way before anything else |
| Ears on 1 | When it can be heard | What ships in 1 |
| Three more, watched, and all five again some days later | After 1 is out | Whether 3 goes ahead, and whether 4 has a reason |
| [Ten minutes on an FM-1](acceptance/README.md) | Any time; again after 1 | Whether it does in hands what it does here. **No result has been written down yet** |

**Room is left for** whatever breaks, and that comes first. Open now: the FM-1 list; a load from fm1-base that says absent, damaged or older ([why](box-integrity/README.md)); the [real-synth test](design-by-playing/EXTERNAL.md); PULSE and SWELL by ear; the B36014 chip; and one sentence in the manual that is wrong (in [step 1](roadmap/1-HEAR-THAT-ITS-YOURS.md)).

## Not now

- **A shelf of other people's creations.** There are four of ours on the site, and that is the mechanism. It starts when somebody sends one and says yes to showing it. No accounts, ever.
- **More places, pets, engines or effects.** Nothing seen so far says people run out of them.
- **More MIDI.** What there is hasn't met a real synth yet.
- **A rewrite, plug-ins, a new save format.** [Why not](roadmap/EVIDENCE.md#what-it-stands-on).

Earlier plans, kept as they were: [the first five](roadmap/2026-12-31-first-five.md), [the plan before the first release](PLAN.md).
