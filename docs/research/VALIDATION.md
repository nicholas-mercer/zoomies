# How to know it worked

Performance, listening, open questions, and what to say no to.

## The gate

No musical or sound feature ships on "probably cheap". Three separate questions, and none answers another:

| Question | Answered by | Not answered by |
| --- | --- | --- |
| Is it correct? | Host tests | Listening |
| Does it fit? | A real FM-1, worst case | A computer, or an average |
| Is it good? | People, not told what to expect | Tests passing |

## Where the time goes

Every 256 frames, 5.8 ms, core 1 must finish the music, MIDI, two voices, pads, bass and every effect, and collect four voices from core 2 ([baseline](BASELINE.md#5-performance)).

- **Core 1 is the tight one.** Every idea here lands on it.
- Core 2 runs one job at a time, on voices. Moving effects there is possible in principle, and is a redesign, not a tweak.
- If core 2 is late, core 1 does its voices again **in the same block**. That block is the true worst case.
- Memory is easier: about 133 KB of the pool was free at release. No idea in the roadmap needs a large new buffer.
- Music, MIDI, the queue and the echo belong to the audio interrupt. Settings, undo, history and flash belong to the main loop. Keep it so. Big answers cross by a whole copy under a short lock.
- `base/bsp/docs/CPU.md` warns against 64-bit arithmetic in audio code.

## A proposed limit

Mine, to be confirmed by item 1's measurements. It replaces PLAN's one-core budget:

| Measure | Pass |
| --- | --- |
| Highest load, two cores, any vibe in the worst case below | 80% or less. The guard starts at 88% |
| Late blocks in 10 minutes without saves | 0 |
| Voices dropped with two cores | 0 |
| On one core | Plays, no fault, 3 voices or more |
| Stack left, each core | Known, and at least a quarter free |

Since the highest today is 75% on one unit, a feature gets **at most** a few points until something else gets cheaper.

## On an FM-1

About 25 minutes. Same FM-1, power source and build each time; write down the chip number.

1. Note the version. Clear the counters by restarting.
2. **Each vibe, 1 minute,** as it comes.
3. **Worst case, 5 minutes** in Rust Claws and in Laser Pointer: ZOOMIES full, TAIL, WIDE, GROWL, GRIT, SWIRL, ECHO and ROOMY high, ZOOMIES! and UP held, yarn all the time, a drop every 8 bars, clock coming in, USB MIDI going out.
4. Pack a box and change vibe during a drop.
5. Read `fm1_companion.py params`: load now, highest, notes at once, cores, why the second is off, late blocks.
6. **Repeat step 3 on one core,** in a measuring build with `cpu2 = false`. This has never been measured.
7. Before a release: **one hour** in Rust Claws, then every counter again.

| To add | Why |
| --- | --- |
| Highest time in ticks, not only the smoothed percent | One slow block can hide in an average |
| Time for each stage, and waiting for core 2 | Says where a feature landed |
| Stack margins (`crash_history`, `plat_cpu2_stack()`) | The base can report them; Zoomies doesn't ask |
| A count of `play_missed` and of skipped MIDI notes | Both recover silently today |

Keep these in a measuring build until their own cost is known.

## On a computer

- **Same events.** Keep the event list for 40 seeds and a set of version 1 files. Old creations must match exactly, for ever.
- **Shape of the music,** for 200 seeds over 88 bars: likeness to the theme and to the phrase before, longest gap, notes per bar for each part, chord tones on beats, number of returns. Report changes; don't chase a target.
- **Limits.** Peak, level, silence after stop, no NaN, all knobs at both ends, as `sound_test` does.
- **MIDI.** No note left on, however full the cable. Clock timing unchanged.
- **Extended play.** Four hours of music with random hands: no overflow, no stuck state.

Computer times are for spotting a sudden change only. They say nothing about the FM-1.

## By ear

The step most likely to be skipped, and the only one that says whether it's better.

1. Choose 8 seeds **before** listening, one for each vibe. No swapping out bad ones.
2. Record old and new, 3 minutes each, level matched.
3. At least 5 people, at least 2 who don't make music. Shuffled, not told which is new.
4. Ask: Which would you leave on? Did it go anywhere? Hum the tune. Did anything sound like a mistake?
5. Play it on the FM-1 through headphones and a speaker. Note the volume.
6. Then live with it for a week.

**Keep it** if most prefer it, and nobody hears more mistakes than before. "I couldn't tell" is a no for anything that adds cost or a format change.

For things you play (items 2 and 4), watch without helping. Count how long until they notice, and what they do next.

## Open questions

**Need a real FM-1**

1. What does Zoomies cost on one core?
2. Where does core 1's time go in Rust Claws?
3. Does the browser page work with an FM-1 over a cable?
4. How do B36014 units behave?
5. Do the vibes that were rough before two cores now sound clean? The load says they should; nobody has written down that they do.
6. Can a phone read a QR code off the screen?

**Need ears**

7. How long a pause means "your turn"?
8. How much may a tune change before it's another tune?
9. Does silence sound like a rest or a fault on a small speaker?
10. Does Put It Back mean anything, or is it just a swell?

**Need your decision**

11. When a wandering creation is opened after the engine changes, should it stay on the old one for ever? I've assumed yes.
12. Should Zed or Pancake answer first? I've assumed Pancake.
13. Are you happy being the only judge of what goes on the shelf?

## Saying no

| Idea | Answer | Why |
| --- | --- | --- |
| Drums, tracks, a mixer | **No** | A groovebox. 199 catalogue entries already are |
| Modulation matrix, more pages | **No** | Nine pages is the ceiling PLAN sets |
| More scales or vibes as progress | **No** | More of the same five minutes |
| More randomness | **No** | The lack is reasons, not change |
| Pets that need care, unlocks, streaks | **No** | They're the band, not a chore |
| Samples, granular clouds, wavetables | **No** | Another instrument, and memory other things need |
| A freeze effect | **No** | Others make it their centre |
| Chord-playing keyboard | **No** | Good firmwares do it. Yarn is Zoomies' idea |
| A statistical model of your playing | **Defer** | MANIFOLD does it. Item 2 may be enough, and you can explain it |
| MIDI notes in as yarn | **Defer, promising** | Small and useful with a keyboard, but few beginners would notice. Do it after 2, which gives it a reason |
| Velocity from the keys | **Defer** | Not built in now, and every key fitting matters more |
| Deeper undo | **Defer** | Item 4 covers the common case |
| Song position from a computer | **Defer** | Matters mostly in a studio setup |
| Drift, knobs that move themselves | **Defer** | Breaks "knobs only move when you move them" |
| The Long Thread, the Draught | **Defer** | [Why](ENGINE-AND-EFFECT.md#three-signature-effects) |
| Accounts and a hosted library | **Defer** | [Why](SHARING.md#in-stages) |
| Plugging in opens the website | **No** | It can't. The nearest thing is a Chrome-only notification |
| Effects on the second core | **Defer** | A redesign. Measure first |
