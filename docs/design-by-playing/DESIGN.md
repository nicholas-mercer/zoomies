# Design music by playing: research, decision, control map

Experimental candidate. Written before the code, corrected where building it taught us something. What was built and measured is in
[HANDOFF.md](HANDOFF.md); this is what it is for and why it has this shape.

## 1. What the reference does, and what we take from it

The reference is one official manual: *Labyrinth User Manual*, 62 pages, SHA-256 `1423b166…366b3c`. The copy supplied and the
[official download](https://cdn.inmusicbrands.com/Moog/Labyrinth/LABYRINTH-MANUAL%201.pdf) are the same file, byte for byte. Page numbers below are its own.
The [quantization support page](https://moogmusic-help.freshdesk.com/en/support/solutions/articles/69000872878-moog-labyrinth-setting-quantization-modes) was read too.
The product and downloads pages answered with an empty shell that needs a browser's scripts, so nothing here rests on them.

We take ideas about playing. No name, look, pattern, preset, recording or scale table of theirs is in Zoomies, and Zoomies is not affiliated with them.

| Documented | What it is like to play | Zoomies had | What we make of it |
| --- | --- | --- | --- |
| Two sequencers, each step a gate **and** a stored random value (p. 11, 15) | A rhythm and a tune you can change apart | One hook; the rest worked out from it, eight bars at a time | Four patterns, one a pet. A step has a value, a gate and an accent |
| Each has its own LENGTH, 1 to 8 (p. 11, 35) | Two simple loops that keep meeting differently | LEASH shortened Pancake's reading only | Any length for each of them, one step at a time. The harmony has a length of its own too |
| CORRUPT fully left: the pattern repeats unchanged. To the middle: values change, up to about 25% as the write head passes. Beyond: values 25 to 50%, gates 0 to 50% (p. 11, 16, 36) | One knob from "keep it" to "surprise me", and rhythm survives the first half | TANGLE: how far a retelling strays. At 0 the phrase still changed | TANGLE: 0 is a lock. Left half: small steps in the tune, rhythm kept. Right half: rhythm too. Our rates are lower and curved, for a tune to be lived with |
| The change is made at the write head as the pattern runs | You hear it happen, one step at a time | A new phrase every eight bars | A step changes **just before it sounds**, so what is stored is always what you last heard. That is what makes Catch honest |
| BUFFER keeps bits, lengths and offsets; a press reloads it after drifting (p. 17, 37) | Wander off without fear | SEQ catches; hold goes back | SEQ holds every pattern still **and makes it home**. Let go, and a small TANGLE wanders off and comes back to *that* |
| CV RANGE is applied before the quantizer: same contour, narrower or wider (p. 14, 36) | A tune keeps its shape while its notes change | Notes were chosen per chord | Patterns hold contour; the note is fitted to the chord as it sounds. So one pattern over a moving harmony is several melodies |
| RESET puts both play heads on step 1 (p. 17) | They land together, on purpose | nothing | The big drop: everybody starts over together when Mr. Pickles lands |
| Two clock inputs; independent clocks (p. 31) | Free-running time | One clock | Deliberately not taken. One pulse for all, so it still fits a band and an outside clock |
| EG TRIG MIX makes accents out of two trigger streams (p. 18) | Rhythms that lean on each other | Fixed relations per vibe | Couplings: G can take his rhythm from Pancake's accents, Zed can follow him some steps behind. Change one, and the other follows |
| Note On transposes; clock in; MIDI in only (p. 45-48) | It joins in | Clock and transport only | Notes from outside are yarn, like the white keys. They never move the key or the tempo |
| Oscillators, wavefolder, filter, envelopes, patch bay | The sound itself | its own synth | **Not claimed.** Composition can't give analog sound, voltages, or audio-rate modulation |

### Where each of those stands

Written after the code, 30 December 2026. **Tested** means a program tries it on every run of `tests/run_tests.sh`; it never means anybody liked it.

| From the table | Stands | How to see it fail | Not known |
| --- | --- | --- | --- |
| Rhythm and tune change apart | **Tested** | `music_test` *as_big_as_its_knob*: with TANGLE under half not one gate moves | |
| Any length for each, odd ones too | **Tested** | *apart*, *lengths_whenever*, *together_again*: 15 against 16, 12/16, 7/10, 31/16 and 5/13 come together after exactly their least common multiple and never sooner; lengths turned mid-bar | Whether people hear a groove or a muddle |
| One knob from keeping it to surprising | **Tested**, in numbers | *locks*, *as_big_as_its_knob*: of 64 steps 0, 0.5, 2.6, 5.9 and 37 are away from home at 0, 15, 40, 60, 100; back from 60 to 10, all but 49 of 903 come home in 48 bars | Whether the middle of the knob is where it should be |
| A change is heard as it is made | **Tested** | *comes_back*: what is stored at the end of a bar is what that bar played | |
| Wander off and come back | **Tested** | *comes_back*, *a_time_round*; `keeps.txt`, `earlier.txt`: 567 of 567 parts go on note for note, with odd lengths, without unrolling anything | |
| Same shape over other chords | **Tested** | *in_the_mood*: always in the scale, in range | Whether the shape is recognised |
| Land together | **Tested** | *together_again*: after the drop all heads are on step 1 | |
| Accents, G by Pancake's, Zed behind him | **Tested** that they follow | *in_the_mood*, `g.txt`, `zed.txt` | Whether it grooves |
| Notes from outside join in | **Tested** here; **never with a real keyboard** | `midi_test` *visitors*, *storms*; `visitors.txt`. Off, jack only or both: hold FX | Real cables, a real synth |
| New ideas are new | **It wasn't; tested now** | *more_nights*: over 24 nights 738 of 1,728 "new" ideas had been played before. Now none. Every third night one of them goes back to its first idea, on purpose | |
| A phrase is learned when it's meant | **It was too easy; tested now** | *not_by_accident*: one key hammered was learned as a tune, and the rhythm wasn't looked at | |
| Black keys answer at once | **They didn't; tested now** | `chaos.txt`: on the press, everywhere but MISCHIEF | |
| Two clocks, free-running time | **Left out on purpose** | One pulse for all | |
| A light for every step, eight patterns in a row | **Later,** if ever: a new page is a new design | | |
| Analog sound, patch voltages, modulation at the rate of sound | **Can't be had** from an update that composes | | |
| Notes out of the FM-1's jack | **Can't be had:** it's an input | | |

What else we leaned on, and how hard. (Found by search; "read" means more than the abstract was read.)

* [Toussaint 2005](https://cgm.cs.mcgill.ca/~godfried/publications/banff.pdf): spreading k onsets as evenly as possible over n steps gives many traditional timelines. One of nine onset families here, not the only one: evenness everywhere would be a new sameness. Summary only.
* [Pachet and Roy 2011](https://link.springer.com/article/10.1007/s10601-010-9101-4): user control as constraints on a stochastic process, and that general solving costs more than walking left to right. We keep the idea (chance inside fixed limits) and avoid the solver: every limit here is checked on the one step being changed. Abstract only.
* [Witek et al. 2014](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3989225/): in funk drum breaks, *medium* syncopation was rated the most danceable and pleasant. Supports a strong pulse under the oddness, and a limit on off-beat accents. Abstract only.
* Timing: the evidence is mixed. [Kilchenmann and Senn 2015](https://pmc.ncbi.nlm.nih.gov/articles/PMC4542135/) found small effects, in expert listeners only; a [2022 swing study](https://www.nature.com/articles/s42005-022-00995-z) found slightly late downbeats with synchronised off-beats helped. So: small, fixed, per-part placement you can switch off for a comparison; no random jitter, and no claim that it is "human". Abstracts only.
* Repetition and liking: hearing unfamiliar music again tends to raise liking, with a limit ([Margulis, OUP](https://blog.oup.com/?p=58943)). Supports remembering what is *repeated*, and phrases that return changed. Popular summary only.

## 2. Why fresh ideas sound alike today

Read from `band.c` and `manners.h` at `26194ca`; counts are from the December audit's 200 seeds a vibe.

1. **Everybody starts the same way.** In `band_new`, what G and Zed do first, the part of the song, and the order they come in are fixed by the vibe. All 200 seeds share them. That is the first minute, and it is the minute in which you judge a new tune.
2. **One rhythm family a vibe.** A seed picks among variations of one grid; two seeds share about a quarter of their onsets exactly, and nearly all of the feel.
3. **One unit of time.** Every part turns over every two bars and every eight. Nothing can slide, so there is only ever one relationship between the parts.
4. **Harmony moves at one pace.** Four or eight changes in eight bars, always.
5. **Loudness and place are flat.** Chords always go out at velocity 90 and the synth ignores even that. Swing moves everybody by the same amount.
6. **You can't steer it.** Changes come on a schedule. TANGLE sets how far they stray and 0 doesn't stop them. No gesture changes one part and leaves the rest.
7. **It takes everything you throw as equally important.** Three notes and it is a theme, with no way to say "that was nothing" or "that one".

Five words that are easy to mix up, as they are now used in the code, the help and the tests: *restoring* a save (exactly what was kept), *restarting* the clock (same patterns, first step), *new notes* (ARP: another premise, same sound), *clean slate* (the vibe's own settings, same tune number), *new sound* (hold ARP: patterns untouched).

## 3. Two ways to get there

**A. Extend the living band.** Keep mind, plan and page; give the plan variable lengths and an edit log. **B. Interacting patterns.** Four small stored patterns that run by themselves over a shared harmony and pulse.

| | A: extend | B: patterns |
| --- | --- | --- |
| Unequal lengths | Against the grain: a page is two bars by definition. Pages would have to become the lengths' common multiple, or lie | A head each. Nothing is ever unrolled, so 31 against 16 costs what 16 against 16 does |
| A true lock | The phrase is re-derived every 8 bars, so a lock means freezing the derivation and every exception to it | Don't write to the pattern |
| "One small change" | A mind's field changes a whole part | One step changes |
| What is saved | Inputs to a 1,390-line derivation. Any fix to it changes old tunes, which is why there are looks and ways | The notes themselves. The code may improve and a kept tune stays kept |
| Work | Three pieces of planning spread over steps | A few cells a step, always |
| Long form | Its strength: minds remember chapters | Must be added: homes, chapters, returns |
| Risk | Two engines, four looks and five ways to carry | Loops can be dull if the patterns are; the premises must be good |

**Decision: B, as a clean replacement.** The owner has no saved work to protect and asked for an architecture without historical workarounds. The loop, the band, `WAY_*`, `LOOK_*` and `MANNER_*` go. What A was good at comes along as small explicit parts: a *home* for each pattern, a *chapter* that brings one new part at a time, parts of the song, and answers to what you play. The baseline stays playable at `26194ca`, which is what the comparisons render.

## 4. How it works

**A step** is one byte: a value (0..31), an accent (0..3) and a gate. **A pattern** is up to 32 steps for the tune and 16 for the others, with a length and a head. The four: *the tune* (Pancake), *sparkles* (Zed), *bass* (G), *chords* (Mr. Pickles: a one-bar rhythm, and a cycle of one to eight chords). UNDER THE SOFA swaps two jobs: G plays the tune pattern, and Pancake the short answers.

**A premise** is what a seed decides, each part of it apart from the others: onset family (nine), contour (eight), the four lengths, how many chords and how long each lasts, what G does with the tune (lock, gaps, pulse, hold, off-beat, own cycle, threes, walk), what Zed does (bells, follow, own figure, gaps, doubling, drip), how the chords are played, register, who begins, and which part of the song it opens on. A vibe says which of these it allows, so a place still has a character.

**One pulse.** Every head moves one step on every sixteenth, whatever its length. Swing and part timing move sounds, not heads. An outside clock therefore still means what it says.

**TANGLE** is one knob in front and five numbers inside: how likely a change is, how large, whether gates may change, how hard things are pulled home, and which steps are anchors.

| TANGLE | Changes | Rhythm | Comes home | Anchors |
| --- | --- | --- | --- | --- |
| 0 | none at all | fixed | nothing to come home from | all |
| to 50 | few, a step or two up or down | fixed | yes, while Zed is up | strong accents |
| 51 to 60 | more, larger | starts to change | yes, while Zed is up | strong accents |
| above 60 | many | changes | not until you turn it down | the first step |

**What 0 locks, exactly:** every pattern's notes, accents and rhythm, the chords, and new parts at chapters. **What stays free:** LEAP and TRIP if they are up (they change how a step is *played*, never what is stored), who plays when (SONG; black key 5 stops that), ZOOMIES, lengths sliding against each other, and yarn still in the air. SEQ holds LEAP, TRIP and the song still as well.

**Capture.** Three things that are easily confused:
* *Freezing the patterns* is what SEQ does. All of them hold still with their lengths, so 12 against 16 goes on sliding, exactly, for as long as you like.
* *Looping an excerpt* (these 8 bars, again and again) it does **not** do. With 31 against 16 that would cut the pattern somewhere, or need its common multiple.
* *Storing a starting point* is what a box does: the patterns, homes, lengths, chords, where every head was at the start of the bar, and the bar count that luck depends on. Opened, it carries on from there.

**Learning.** Every note you throw sounds, bounces and fades: exploring costs nothing. Throw a phrase of three or more notes *again*, the same keys in about the same rhythm (one wrong note is forgiven; one key over and over is not a phrase), or throw his answer back at him, and that is how you say "that one": it becomes the tune, home included, and everything coupled to the tune follows. Nothing else is learned. With no player at all, the patterns develop by TANGLE and chapters.

**Limits.** Every loop in the audio path is bounded by a pattern's length (32), a table, or the event queues (16 a tick, 24 waiting). Notes that should come early are handled by thinking 6 ticks before a step and waiting; nothing looks further ahead. No heap, locks, I/O or floating point in it.

## 5. Control map

Nothing moves. Two knobs mean more, and two holds are new. On MISCHIEF only, black keys 1 to 4 act when you let go, so that a hold can mean something there; everywhere else they act on the press, as they always did.

| Control | Before | Now |
| --- | --- | --- |
| MISCHIEF: **TANGLE** | how far a retelling strays | how much everybody's patterns change. All the way left, nothing changes |
| MISCHIEF: **LEASH** | 14 lengths, for Pancake | how many steps the tune has: any number, 1 to 32 |
| **hold black 1-4 and turn TANGLE or LEASH** | nothing | only *theirs*. For Mr. Pickles, LEASH is how many chords before they start over |
| black 1-4, tapped | bed, up | the same. On MISCHIEF, on letting go; held for half a second there, nobody goes to bed |
| **hold FX** | nothing | whose notes from outside count: the jack only (as it comes), jack and USB, nobody's |
| **SEQ** | these eight bars | everyone's patterns, held still, and home from then on. Hold: earlier ones |
| **REC** | the big drop | the same, and everybody starts over together when he lands |
| white keys, and MIDI notes | three notes: a theme | yarn. The same phrase twice: his tune now |
| LEAP, TRIP, ZOOMIES, ARP, SONG/LOOP, SAVE, HOME, GLO, OCT, PRESETS and every sound knob | | as they were |

### The first minute, in plain words

1. It starts by itself, with a few of them playing and a groove you can nod to. *Nothing to do yet.*
2. Tap ARP a few times. Each one is a different idea: who begins, how busy, how the chords move. Stop at one you like.
3. HOME twice: MISCHIEF. Turn TANGLE all the way left. It repeats, exactly. A little right: now and then one note moves, then comes back.
4. Turn LEASH down from 16 to 12. The tune now comes round before the bass does. Same notes, new groove.
5. Hold Zed's key and turn LEASH: only her loop changes. Turn TANGLE: only she wanders.
6. Something good happens. SEQ. It holds still. Too late? Keep holding: it goes back.
7. Throw three white keys. He throws them back. Throw them again: that's his tune now.
8. REC. When Mr. Pickles lands, everybody is together again.
9. SAVE, then a white key. It fits, it sits.
