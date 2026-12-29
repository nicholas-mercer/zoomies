# Zoomies: design plan and roadmap

Firmware for the M-VAVE FM-1. Three cats chase yarn around a room, the yarn plays the notes, and you shape the sound.
Sometimes a dog happens.
Beautiful chaos, no music theory needed.

Status: M0 runs in the browser and builds for the FM-1, but has not been on one yet. M1 is in progress, with the core of
M2 pulled forward so there are notes to shape. Written 29 December 2026.

## 1. What we promise the player

1. **Sound first.** Turn it on and it is already playing, softly. You start by shaping a sound, not by building one.
2. **No wrong notes.** Every key, bounce and surprise lands in the current mood's scale.
3. **Anything you touch is yours.** The music drifts by itself, but a knob you have turned stops drifting.
4. **Nothing is lost by accident.** Every surprise can be undone, and switching off keeps your place.
5. **Plain words up front, real words underneath.** A knob says GROWL, with "wavefold" in small print below it.
6. **Solid beats clever.** A feature that can crash, click or confuse does not ship.

### What we learn from SHRUB

SHRUB, by Steve Duda of Xfer Records, is the quality bar. It is free but closed source, so we copy habits, not code:

| SHRUB does this | Zoomies does this |
| --- | --- |
| Restores your working sound after power-off | Same |
| Warns "EDITED, TURN AGAIN" before dropping your edits | Same idea, when changing vibe |
| Shows a changed value's name in big type for a moment | Same |
| Glides values between knob clicks | Same, on every sound control |
| Opens on a preset, with the depth on pages of OSC, LFO and matrix | Opens on a playing room, with 24 controls in total and no matrix |

## 2. Your answers, as decisions

| # | Decision |
| --- | --- |
| 1 | Plays at power-on. A setting, START: PLAYING / ASLEEP, makes it wait for a key instead |
| 2 | White keys drop yarn, always in tune |
| 3 | Bouncy and on the beat by default. A FEEL knob runs from loose to looped |
| 4 | One deep sound plus a simple bass or drone. No drums in 1.0 |
| 5 | Knobs 1-4 are BRIGHT, FUZZY, BOUNCY, DREAMY, with detail pages underneath |
| 6 | 24 sound controls in total, four at a time |
| 7 | Surprise button: tap for new notes, hold for a new sound |
| 8 | Chunky, colourful pixel art |
| 9 | Three cats: a black Bombay, a torbie and a tabby |
| 10 | Saving and sharing come first after the core works |
| 12 | Varied vibes that flow into each other, and the player steers |
| 13 | Free and open source |

## 3. The first minute

| When | What happens |
| --- | --- |
| Power-on | A short splash, then the room. A vibe is picked and starts softly |
| First knob turn | The sound changes at once and the knob's name appears big |
| First white key | A yarn ball drops, with its note sounding on the press, then it bounces in time |
| Turn ZOOMIES up | The cats wake, run and bat everything. Down again, they curl up |
| Tap SURPRISE | New pattern, same sound. Hold it: new sound, same pattern |
| Hear something good | Press CATCH and the last two bars loop while you shape the sound |

## 4. The controls

Printed FM-1 labels on the left. The four knobs always shape sound, except on the BEAT, MOOD and SETTINGS pages.

| Control | Zoomies |
| --- | --- |
| KNOB 1-4 | The page's four controls. On the room: BRIGHT, FUZZY, BOUNCY, DREAMY |
| ALGORITHM | **ZOOMIES**: how wild the cats are, from any page |
| PRESETS | The vibe |
| SELECT | Next or previous sound page |
| White keys (16) | Drop a yarn ball, low notes left, high notes right |
| Black keys 1-3 | G, Pancake, Zed: tap to call one, hold to send it to bed or wake it |
| Black key 4 | Mr. Pickles |
| Other black keys | Unused and unlit in 1.0 |
| OCT- / OCT+ | Shift the yarn's octave |
| PLAY | Pause or resume the room |
| REC | **CATCH**: loop the last two bars. Press again to let go |
| ARP | **SURPRISE**: tap for notes, hold for sound |
| HOME | Back to the room. Hold: **undo** the last surprise or vibe change |
| EDIT | TONE, press again for CLAWS |
| ENV | TOUCH |
| LFO | WIGGLE |
| FX | SPACE |
| SEQ | BEAT: tempo, FEEL, swing, density |
| SEL | MOOD: scale, root note, bass style, drift on/off |
| SAVE | Save, load and share |
| GLO | Settings: start mode, brightness, key lights, MIDI channel |

CATCH, SURPRISE and ZOOMIES do not match their printed labels, so the room screen shows small reminders until each has
been used once. A printable overlay is a cheap extra.

### The 24 sound controls

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| **ROOM** (macros) | BRIGHT | FUZZY | BOUNCY | DREAMY |
| **TONE** | SHAPE (waveform) | WIDE (detune) | METAL (FM) | UNDER (bass level) |
| **CLAWS** | GROWL (wavefold) | GRIT (drive) | AIR (noise) | SQUELCH (resonance) |
| **TOUCH** | SOFT (attack) | LENGTH (decay) | TAIL (release) | SNAP (filter envelope) |
| **WIGGLE** | SPEED (LFO rate) | AMOUNT (LFO depth) | WHERE (target) | SWIRL (chorus) |
| **SPACE** | ECHO (delay mix) | GAP (delay time) | ROOMY (reverb) | PUMP (ducking) |

Macros push several detail controls together, around wherever you left them, so opening a detail page never undoes a
macro:

- **BRIGHT:** filter cutoff, plus a little METAL
- **FUZZY:** GROWL, GRIT and AIR
- **BOUNCY:** shorter LENGTH and TAIL, more SNAP
- **DREAMY:** SOFT, TAIL, SWIRL, ECHO and ROOMY

## 5. How yarn becomes music

### Bounces that land on the beat

A normal physics simulation hits walls at random moments. Delaying the note to the next beat would make the picture and
sound disagree. So Zoomies plans each flight in advance:

1. When a ball leaves a surface, work out its path and where it lands.
2. Work out how long that would naturally take.
3. Stretch or squeeze the time so it lands on a beat division.
4. Play the note and draw the impact at that same moment.

This also makes patterns cheap to run and exactly repeatable, which saving and sharing depend on. The planner uses whole
numbers only, so the browser and the FM-1 always agree. Balls pass through each other in 1.0.

**FEEL**, one knob:

| Range | Result |
| --- | --- |
| Loose | Natural bounce times, like wind chimes |
| Bouncy (default) | Bounces land on sixteenths |
| Looped | On the beat, and increasingly likely to repeat the last bar instead of improvising |

### Which note plays

- Each ball remembers its key's note. The floor plays that note, and each shelf plays a few scale steps higher.
- A harder hit is louder and brighter. A bigger ball is lower and rings longer.
- At most 6 balls, and at most 2 new notes at once. When a seventh drops, a cat carries the oldest away.
- Unless the cats are asleep or the room is paused, the room is never silent for more than two bars: a cat fetches a ball.

### Moods

Five notes per octave, so 16 white keys cover just over three octaves.

| Mood | Based on |
| --- | --- |
| SUNNY | major pentatonic |
| COZY | five notes from a major seventh and ninth |
| MOODY | minor pentatonic |
| MIDNIGHT | five notes from natural minor |
| SPOOKY | five notes from Phrygian, tense on purpose |

## 6. The cast

The real household. G and Pancake are boys, Zed is the one girl cat.

| Cat | Looks | Personality | Musical job |
| --- | --- | --- | --- |
| **Pancake** | Tabby | The steady hunter | Bats yarn on strong beats and keeps the groove going |
| **Zed** | Torbie | The agent of chaos | Off-beat swats, sudden sprints, sometimes knocks yarn to a new note |
| **G** | Black Bombay | The shadow | Sleeps on the bass. Every few bars, stretches and moves it to another note that fits |

### Mr. Pickles

A little black pitbull, and the big moment. He is not a fourth player. He is an event, like the drop in a dance track:

1. **The warning.** Ears go up, the cats freeze, and the sound thins out for up to a bar.
2. **The charge.** He barrels through, the cats leap to the shelves, and all the yarn scatters.
3. **The drop.** On the next bar everything lands at once, with a new pattern and the full sound back.

Black key 4 calls him. With ZOOMIES at maximum he sometimes turns up uninvited, never twice within 16 bars. He never
changes your sound settings, he leaves a caught loop alone, and undo brings back the pattern he wrecked.

G and Mr. Pickles are both black, so they need clearly different shapes, eye colours and a rim light to read on a dark room.

**ZOOMIES** runs from all asleep (yarn settles, only the bass remains), through one curious cat, to all three sprinting.
Sending one cat to bed removes its job from the music, which gives beginners an arrangement tool without a mixer.

Idle details: ears follow the knob being turned, eyes shine in dark vibes, and the cats curl up together when paused.

## 7. The sound engine

```
yarn notes -> up to 6 notes of one deep sound:
              2 oscillators (shape, detune, FM) + noise
              -> wavefolder -> filter -> envelope  --+
G          -> 1 bass or drone note                  --+-> drive -> chorus -> echo -> reverb -> limiter
```

- One LFO and one filter envelope. No patching or matrix in 1.0.
- PUMP ducks the sound on the beat, giving a dance-music pulse without a kick drum.
- Each vibe sets a safe range for every control, so full-left and full-right are both usable.
- Loudness is evened out as drive and folding rise. A limiter comes last.

### Vibes

A vibe sets the sound, mood, tempo, FEEL, room colours and safe ranges. Ship 12, starting with these 6. The names
describe a feeling and never use an artist's name.

| Vibe | Feeling | Starting point |
| --- | --- | --- |
| **Big Room, Small Cat** | Wide, glowing, pulsing | Detuned saws, PUMP, long build |
| **Black Fur** | Heavy, slow, cinematic | Dark filter, low drone, GRIT |
| **Rust Claws** | Industrial, broken, tense | Wavefold, noise, SPOOKY |
| **Sunbeam** | Warm afternoon | Soft triangle, long room |
| **3 AM** | Late, glassy, restless | FM bells, dotted echo |
| **Toy Box** | Bright and silly | Short plucks, high notes |

The first three come from your taste: Deadmau5, Lorn (*The Maze to Nowhere* is the touchstone for
Black Fur) and NIN.

**Drift** slowly moves untouched controls inside the vibe's range and occasionally varies the pattern. It can be turned
off on the MOOD page.

## 8. Saving and sharing

- **Autosave:** your place is stored a few seconds after you stop changing things.
- **Slots:** 32 creations, named automatically ("Sleepy Rust 12"), so there is no letter-by-letter typing.
- **Undo:** one level in 1.0, covering surprises and vibe changes.
- **Share by QR code:** SAVE, then SHARE, draws a QR code. Scanning it opens the browser version playing your creation.
  The creation travels inside the link itself, so there is no account or server storage.
- **Load a shared one:** the web page sends it to an FM-1 over USB.

A creation stores the vibe, random seed, 24 controls, tempo, FEEL, mood, cats, yarn, and the caught loop if there is one.
The whole link must fit a version 9 QR code (230 characters), which draws at 3 pixels per square on this screen.
Every record carries a version number so old creations keep loading.

## 9. How it is built

| Topic | Choice |
| --- | --- |
| Base | [fm1-base](https://github.com/tidelands/fm1-base), pinned at `7bc43d4`. It is beta, so we upgrade on purpose, never automatically |
| Language | C, as fm1-base expects |
| Day-to-day testing | The same code in the browser and in a scripted simulator on your Mac |
| Device builds | GitHub Actions, using [fm1-build](https://github.com/zvenson/fm1-build). No Docker needed on your Mac |
| Licence | **GPL-3.0**: it keeps every fork open, and lets us learn from and reuse the many GPL FM-1 projects |
| Bluetooth | Off in 1.0. M-VAVE's chip-maker library conflicts with GPL, though fm1-base has its own compatible stack for later |

```
app/            app.c, app.h, fm1.toml   entry points and settings
app/music/      yarn planner, cats, moods, clock, catch     (whole numbers only)
app/sound/      voice, bass, effects, vibes
app/ui/         room, pages, sprites, QR
app/tests/      simulator scripts
base/           fm1-base, a git submodule
docs/           this plan, the manual
```

The music code knows nothing about the screen, and the drawing code only reads from it. That lets us test patterns
without audio or pictures.

### Budgets

"Known" figures come from fm1-base and felucca-bsp. "Target" figures are ours and unproven until measured on your FM-1.

| Resource | Known | Target |
| --- | --- | --- |
| Audio time | 5.8 ms per block, about 2.09 million cycles per core | Under 60% of one core on average, 80% at peak. The second core stays in reserve |
| App storage | 581 KB, with the template using 77 KB without Bluetooth | Under 400 KB |
| Large buffers | 336 KB pool, with the template using 68 KB | Echo 88 KB and reverb 64 KB, about 220 KB in all |
| Screen | About 21 ms to send a full frame | 30 frames a second, redrawing only what changed |
| Key to sound | | Under 15 ms |

Sprites use 16 colours. The cats share poses with separate stripe and patch colours, so three cats cost little more
storage than one.

## 10. Roadmap

Each stage ends with something you can play and a yes or no from you. We do not start the next until this one feels good.

The order changed on 29 December 2026: hardware waits until the browser version has real sound and plays itself. M0's
check on an FM-1 moves to the end of M1. The test unit has SHRUB on it, so back that up first.

### M0: It runs
- Copy the template, rename it, pick an unused firmware identity, add the licence and README
- Browser version, simulator tests, and GitHub device builds working
- **On your FM-1:** back it up, install Zoomies, then go back to stock and return
- **Done when:** a key makes a sound in the browser and on your FM-1, and the way back is proven

### M1: A sound worth touching
- The deep sound, bass, effects and four macros, over a simple built-in riff
- First two vibes: Big Room, Small Cat and Black Fur
- **On your FM-1:** measure processor load and listen on speaker and headphones
- **Done when:** you lose ten minutes to four knobs, and no setting is painful or silent

### M2: Yarn
- Beat-aware bounces, white keys, moods, FEEL, tempo, CATCH
- Plain circles for yarn: feel before art
- **Done when:** someone with no music background makes something they like within a minute, without instructions

### M3: Cats
- G, Pancake and Zed with their jobs, the ZOOMIES knob, calling and bedtime, pixel art and animation
- Mr. Pickles and the drop
- **Done when:** you can hear which cat is awake with your eyes closed

### M4: Depth
- All 24 controls, 12 vibes, Drift, SURPRISE and undo
- **Done when:** 50 surprises in a row give no duds, and undo always works

### M5: Keep and share
- Autosave, 32 slots, QR sharing, web page to load a shared creation
- **Done when:** a phone scan plays what the FM-1 was playing, and pulling the power mid-save loses nothing older

### M6: Public beta, then 1.0
- Settings, manual, first-use hints, installer page
- 5 to 10 outside testers, including complete beginners and at least one FM-1 with the newer flash chip
- **Done when:** the release checks below pass, then submit to The Firmware Hub

### After 1.0
MIDI out so the cats play other synths, clock sync, simple drums, more rooms and cats, yarn-string patching, Bluetooth.

## 11. Release checks

Automated, on every change:
- Every playable note is in the current mood
- The same seed gives the same pattern, and the browser and device planners match
- Output never exceeds the limit, and every control at both extremes still makes sound
- Saves survive a restart, and old save versions still load

By hand on an FM-1, before each release:
- One hour at full ZOOMIES with no audio dropouts
- Install from stock, update over the last version, return to stock
- Interrupt an update and recover
- Speaker, headphones, battery and USB power

## 12. Risks

| Risk | What we do about it |
| --- | --- |
| Bounces feel robotic once they fit the beat | Prove it in M2 with circles, before any art. FEEL has a loose end |
| Six rich notes are too heavy | Measure in M1. Then use the second core, or drop to four notes |
| Random sounds include ugly ones | Safe ranges per vibe, and the 50-surprise test |
| It grows complicated | 24 controls is a ceiling. Something new replaces something old |
| fm1-base changes under us | Pinned version, upgraded between stages |
| Someone's unit fails to save | fm1-base accepts both flash chips. Test both before 1.0 |

## 13. Still open

1. Real habits worth animating, for any of the four.
2. Whether your FM-1 has the older or newer flash chip. We find out in M0.
3. "Zoomies" does not appear in either FM-1 firmware list. We have not done a trademark search.
