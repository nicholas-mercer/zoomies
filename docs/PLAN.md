# Zoomies: design plan and roadmap

Firmware for the M-VAVE FM-1. Three cats chase yarn around a room, the yarn plays the notes, and you shape the sound.
Sometimes a dog happens.
Beautiful chaos, no music theory needed.

Status: this is the plan as it was before the first release; what comes next is in [ROADMAP.md](ROADMAP.md). Since then fourteen betas have come out, the latest v1.8.2-beta1, for one kind of FM-1 so far: [what is in it](RELEASE-NOTES.md).
[V1-CANDIDATE.md](V1-CANDIDATE.md) says what is in it, what was checked and what is not done; [MANUAL.md](MANUAL.md) how to
play it; [PUBLISHING.md](PUBLISHING.md) what has to be true before anyone else gets it. Where this plan and those two differ, they are right. Written 29 December 2026.

## 1. What we promise the player

1. **Sound first.** Turn it on and it is already playing, softly. You start by shaping a sound, not by building one.
2. **No wrong notes.** Every key, bounce and surprise lands in the current mood's scale.
3. **Anything you touch is yours.** The tune wanders by itself. A knob never moves unless you, or a new vibe, move it.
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
| Opens on a preset, with the depth on pages of OSC, LFO and matrix | Opens on a playing room, with plain-word pages of four knobs and no matrix |

## 2. Your answers, as decisions

| # | Decision |
| --- | --- |
| 1 | Plays at power-on. A setting, START: PLAYING / ASLEEP, makes it wait for a key instead |
| 2 | White keys drop yarn, always in tune |
| 3 | Bouncy and on the beat. The FEEL knob became ZOOMIES, MISCHIEF and SWING |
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
| Tap ARP | New pattern, same sound. Hold it: new sound, same pattern |
| Hear something good | Press SEQ and the loop stays as it is while you shape the sound |
| Play with others | Press GLO, tap a white key in time, turn KEY to match, turn G down if you have a bass player |

## 4. The controls

**One screen, everywhere** (since 29 December 2026). The top is always your four knobs, in the order they sit on the FM-1.
The middle is a picture of what they do, drawn from the sound itself. The foot says where you are or what you are touching.
There are no menus and no lists: every page is four knobs. Two colours a vibe, white only for what is touched or sounding
this moment, and fur is the only other colour. The idea of knobs on top with the sound in the middle was learned from
Baud Girl's FM-1+VA. Its code, colours and drawings are not used.

| Control | Zoomies |
| --- | --- |
| KNOB 1-4 | The page's four. On the room: BRIGHT, FUZZY, BOUNCY, DREAMY |
| ALGORITHM | **ZOOMIES**: how busy it is and how much the cats meddle, from any page |
| PRESETS | The vibe. Asks for a second turn when your own sound would be lost |
| SELECT | Next or previous page |
| White keys (16) | Drop yarn: it sounds at once, bounces on the beat, and stays in the loop four times round |
| OCT- / OCT+ | Shift the octave |
| PLAY | Nap or wake. Hold: whether it starts asleep at power-on |
| ARP | **SURPRISE**: tap for a new hook, hold for a new sound |
| SEQ | **CATCH**: the loop stays exactly as it is, and so does the part of the song. Again: let go |
| HOME | Back to the room, and from the room to MISCHIEF. Hold: **undo** the last surprise, vibe change, opened, packed-over or emptied box, creation from a computer, or yarn thrown into a caught loop. Keep holding: **clean slate**, everything as the vibe has it (undo works on that too) |
| EDIT, ENV, LFO, FX | TONE (again for CLAWS), TOUCH, WIGGLE, SPACE |
| SEL | THE CREW: how loud each of them is. G at 0 leaves room for a bass player. Again: **THE HOUSEHOLD**, how they are. Hold: whether their moods get into the music |
| GLO | THE BAND: tempo, key, mood, swing. White keys there tap the tempo. Hold one: the vibe's own tempo, key, mood and swing. GLO again, or held anywhere: **ASK A CAT** |
| REC | **Mr. Pickles**: the drop, on the next bar |
| Black keys 1-4 | Send G, Pancake, Zed or Mr. Pickles to bed, or call them back |
| Black key 5 | SONG (it arranges itself) or LOOP (everyone, all the time) |
| Black keys 6-10, held | STUTTER, BACKWARDS, ZOOMIES! (twice as fast), UP (an octave), DIVE (under water) |
| Black key 11 | Mr. Pickles again |
| SAVE | **BOXES**: sixteen cardboard boxes, one for each white key. Tap an empty one to pack what is playing, a full one to open it, hold to pack over it |

**Ask a cat** is the help: hold GLO, touch anything, and whoever knows says what it does, in four short lines and how it is now. Nothing changes.
Let go of GLO and it stays; tap GLO and you are back where you were (docs/HELP-UX.md). The words are all in `app/ui/help.h`, and a test checks that they fit. Turning ALGORITHM swaps the four knobs for one long
thread from CALM to CHAOS, because the word printed on the FM-1 says nothing about what it does here.

Tempo, key, mood and swing are the vibe's until you change one. From then on they are yours and stay when the vibe changes.

### The pages

| Page | Knob 1 | Knob 2 | Knob 3 | Knob 4 |
| --- | --- | --- | --- | --- |
| **ROOM** (macros) | BRIGHT | FUZZY | BOUNCY | DREAMY |
| **TONE** | SHAPE (waveform) | WIDE (detune) | METAL (FM) | CHONK (sub oscillator) |
| **CLAWS** | GROWL (wavefold) | GRIT (drive) | AIR (noise) | SQUELCH (resonance) |
| **TOUCH** | SOFT (attack) | LENGTH (decay) | TAIL (release) | SNAP (filter envelope) |
| **WIGGLE** | SPEED (LFO rate) | AMOUNT (LFO depth) | WHERE (target) | SWIRL (chorus) |
| **SPACE** | ECHO (delay mix) | GAP (delay time) | ROOMY (reverb) | PUMP (ducking) |
| **THE CREW** | PANCAKE (hook) | ZED (sparkles) | G (bass) | PICKLES (warm chords) |
| **MISCHIEF** | TANGLE (notes wander) | LEAP (octave jumps) | TRIP (stutters and stumbles) | LEASH (steps before it starts over) |
| **THE BAND** | TEMPO | KEY | MOOD | SWING |

Macros push several detail controls together, around wherever you left them, so opening a detail page never undoes a
macro:

- **BRIGHT:** filter cutoff, for everyone
- **FUZZY:** GROWL, GRIT and AIR
- **BOUNCY:** shorter LENGTH and TAIL, more SNAP
- **DREAMY:** SOFT, TAIL, SWIRL, ECHO and ROOMY

## 5. How yarn becomes music

The first version played wherever balls happened to land. It was always in tune, but nothing in it could be remembered, so
it was replaced on 29 December 2026 by a hook the cats play with.

- **The hook** is two bars, knitted from a seed: a rhythm that suits the vibe, small steps, a step back after a leap. The
  second bar starts as the first did, answers it, and comes home.
- **Every sixteenth has a stitch with a rank.** ZOOMIES decides how many play: at 0 only the bones, at 100 nearly all.
- **The boys** bat a stitch up or down now and then, more often as ZOOMIES rises. **Zed** puts them back exactly where they
  were, but the livelier it gets the less they listen, and with her in bed nobody does. A loop you caught, or took out of a
  box, is what she keeps them to from then on. She also adds
  sparkles above.
- **G** has the bass, in the vibe's own rhythm. **Mr. Pickles**, asleep, is the chords. Four chords, two bars each.
- On a beat, a note never sits a semitone or a tritone from the bass. At most three notes start at once.
- **What you see is what plays.** Balls on the thread are the notes, faint dots are the ones ZOOMIES would bring in, the
  thread shakes with the sound, and the white ball is where the music is.

Whole numbers only, so the browser and the FM-1 always agree.

### Chaos that lands on its feet

- **MISCHIEF** is four kinds of chance. All but LEASH grow with ZOOMIES, and at the very bottom the loop stands still.
- **LEASH** shortens the hook to as few as 3 steps while bass and chords keep their bars, so it slides against them.
- **Held keys** bend time and always come back in on the beat, because the song never stops counting underneath.
- **CATCH** freezes the chance too: the stutters and leaps you heard come round again exactly. With a short LEASH the whole
  thing comes round after as many bars as it takes the hook and the chords to meet again.

### The song

On by default. Parts of 4 or 8 bars, round and round: waking up, finding their feet, everybody, a breather with the drop,
zoomies, just the cats, settling down. Each part decides who rests and how lively it is, on top of your ZOOMIES. Anyone you
send to bed stays there, and anyone you call gets up at once.

**CATCH holds the part too:** whoever is resting goes on resting, and the song's own drop does not come. You can still call
Mr. Pickles; afterwards it is as it was. Press SONG with a loop caught and the song arranges that loop. Let go, and the part it
was in starts over.

### MIDI

- **Out, over USB only.** The FM-1's jack is an input. Channels: 1 Pancake and your yarn, 2 Zed, 3 G, 4 Mr. Pickles.
- **Clock out,** with Start on the first beat of a bar, so a DAW counts the same bars.
- **Clock in,** from USB or the jack: Zoomies takes its tempo, Start, Stop and Continue. The first clock to speak leads and any
  other is ignored until it stops. A second without it and Zoomies plays on by itself at that tempo, which is then the tempo.
- **No note stays on.** A note goes out only with room to let go of it, a note-off that finds no room waits, and a computer that
  is plugged in again is first told to let go of everything.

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

The real household. G and Pancake are boys, Zed is the one girl cat. G is the oldest, Pancake the middle one, Zed the youngest.

| Cat | Looks | Personality | Musical job |
| --- | --- | --- | --- |
| **Pancake** (PC) | Tabby: big cheeks, a white blaze that leans to one side, white bib and mitts, orange belly | The cattiest cat there is. Huggable, chill, always happy; loves love, treats, chasing and naps | Chases the yarn, plays the tune, and knocks it about because it is fun. Brings your yarn back |
| **Zed** (Zephyr) | Torbie: small, big ears, black patch and orange blaze on her forehead, eyes half shut, coral collar | The little big baby. Stubborn, rock solid, wants things exactly as they were | Sparkles, between the beats. Keeps the boys in line by putting the tune back |
| **G** (Mr. Guinness) | Black Bombay: small curled ears, pale eyes under heavy lids, a white heart on his chest | Not a beginner's cat. Grumpy, hard headed, jealous of the dog; a big scary panther who is a big baby and wants his dad | The bass. After Mr. Pickles' drop he plays more of it, so as not to be outdone |

### Mr. Pickles

A black pitbull with a white blaze, a white freckled chest, one ear that never decided, and a purple and pink collar. Ten
months old, and twice the size of anyone else. Love, chaos and insanity: he is always at your side, asleep or at full speed.

Asleep he is the chords. Awake he is the big moment, like the drop in a dance track:

1. **The warning.** He sits up. G watches him. It builds, and then it all goes quiet.
2. **The drop.** Everything lands at once, and he has the zoomies: laps of the whole room. Pancake chases him, G growls as he
   goes by, and Zed leaves until it is over. The tune gets knocked about at the drop and again halfway.
3. **The flop.** Then he is out cold, and the chords carry on.

Called back to sleep, or when you press PLAY, he needs one lap first. He follows you to every sound page.

He never changes your sound settings and he leaves a caught loop alone.

As built: REC or the last black key calls him, and the song calls him once each time round. One bar of climbing notes and noise,
a beat of silence, then the boom, with everyone up and a few stitches knocked about.

G and Mr. Pickles are both black, so they need clearly different shapes, eye colours and a rim light to read on a dark room.

**ZOOMIES** runs from all asleep (yarn settles, only the bass remains), through one curious cat, to all three sprinting.
Sending one cat to bed removes its job from the music, which gives beginners an arrangement tool without a mixer.

Zed does not dance. A new tune, sound or vibe gets wide eyes and then her back for a few seconds. A caught loop gets a slow
blink. Asleep, she now and then has one leg in the air.

Pancake is happy about all of it. Yarn, or being woken, is a treat: a leap and a heart. While he is up your yarn stays in the
loop twice as long. When it is calm he sits and purrs instead of running. He sleeps on his back and kneads the air, and
wears his blue bandana for the drop and when something is kept.

G glares; it is only his face. He keeps an eye on Mr. Pickles, and is content when the dog stops playing. Left alone for 45
seconds he comes right up to the glass and stares; touch anything and he melts. He sleeps on your pillow.

As built: whoever is awake dips on the beat and watches the yarn, or the red dot in Laser Pointer. Whoever rests curls up.
Each vibe has its own faint backdrop. Hearts go up when you catch a loop or pack a box.

## 7. The sound engine

```
hook, sparkles, your yarn -> up to 6 notes of one deep sound:
              3 oscillators (shape, stereo detune) + in-tune FM + sub + noise
              -> wavefolder -> 3-pole stereo filter -> envelope --> drive --+
Mr. Pickles -> 3 notes, 6 soft saws, slow filter ---------------------------+-> chorus -> echo -> reverb --+
G           -> bass ---------------------------------------------------------------------------------------+-> limiter
```

- The folder, drive and FM are built to add only overtones of the note. How much else they add is measured in dB, not
  guessed.
- One LFO and one filter envelope. No patching or matrix in 1.0.
- PUMP ducks the sound on the beat, giving a dance-music pulse without a kick drum.
- Each vibe sets a safe range for every control, so full-left and full-right are both usable.
- Loudness is evened out as drive and folding rise. A limiter comes last.

### Vibes

A vibe sets the sound, mood, tempo, rhythm, room colours and safe ranges. Version 1 has these eight. The names
describe a feeling and never use an artist's name.

| Vibe | Feeling | Starting point |
| --- | --- | --- |
| **Big Room, Small Cat** | Wide, glowing, pulsing | Detuned saws, PUMP, long build |
| **Black Fur** | Heavy, slow, cinematic | Dark filter, low drone, GRIT |
| **Rust Claws** | Industrial, broken, tense | Wavefold, noise, SPOOKY |
| **Sunbeam** | Warm afternoon | Soft triangle, long room |
| **3 AM** | Late, glassy, restless | FM bells, dotted echo |
| **Toy Box** | Bright and silly | Short plucks, quick and light |
| **Rainy Window** | Slow, soft, far away | Long tails, COZY, a little air |
| **Laser Pointer** | Can't. Stop. Chasing. | Squelchy saw, fast, driving |

The first three come from your taste: Deadmau5, Lorn (*The Maze to Nowhere* is the touchstone for
Black Fur) and NIN.

**Drift**, slowly moving the controls you have not touched, is not in version 1. The tune already wanders by itself, with
ZOOMIES and MISCHIEF saying how far; a sound that also moves by itself has to be judged by ear, and would have to say which
knobs are whose. Nothing in the firmware pretends to do it.

## 8. Saving and sharing

- **Autosave:** your place is stored once you've left it alone for ten seconds, at least five minutes after the last time while it plays (if you never stop turning things, it doesn't wait for the ten seconds longer than two minutes), because each
  write is a moment of silence on the FM-1. If flash refuses, the screen says NOT SAVED and it tries three more times.
- **Boxes:** 16 creations, named automatically ("COZY NOODLE"), so there is no letter-by-letter typing. A box keeps the tune
  exactly as it went. The layout has a version and is described in `app/save/creation.h`; saves from before it still open.
- **Hints:** left alone, the room suggests one thing you have not tried yet. Each goes for good once you have.
- **Undo:** one level, for everything HOME is said to undo in section 4. Undo again and it is as it was.
- **Share a file:** a creation is a file of 196 bytes, to and from a computer over USB. It is checked whole before anything
  changes, and undo takes it out again. No account, no server.
- **On the website,** the Play page saves and opens the same files, for the browser version and for an FM-1 on USB. The FM-1's own code
  reads them there too, so the two can't disagree.
- **QR codes** are for later: they need a web page to land on, and ours has no address yet. A creation as it is would be 262 letters in
  a link, more than the 230 this screen can draw well, so it would have to be packed tighter first.

A creation has the vibe, all 32 controls, ZOOMIES, tempo, key, mood, swing, octave, who is in bed, the part of the song, the
seed, and the phrase as it goes: every stitch with its loudness, and the yarn in it. How well the household knows you is not in it.

### The household

Each of them slowly gets to know you, and has a mood that passes. The rules are at the top of `app/pets/pets.h`: the same thing
again within 15 seconds counts once, at most 2 a minute each, time counts only while you are there, nothing ever goes down and
nothing is locked. A good mood nudges the music when the chords come round, never in a caught loop: Pancake keeps your yarn
longer, Zed is tidier, G steps up to the next round, Mr. Pickles stirs a little more. Hold SEL and they play it straight.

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
app/play.h      the music plays the sound; MIDI and clocks; who owns what
app/music/      the hook, the song, the cats, catch     (whole numbers only)
app/sound/      voice, bass, effects
app/save/       creations as bytes: flash and files
app/pets/       the household's bonds and moods
app/ui/         room, pages, sprites, help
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
| Audio time | 5.8 ms per block, about 2.09 million cycles per core | Under 60% of one core on average, 80% at peak. The second core does four of the six voices: on a real FM-1, one core was not enough (29 December 2026) |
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
- All 24 controls, eight vibes (12 were planned: eight good ones are enough), SURPRISE and undo
- **Done when:** 50 surprises in a row give no duds, and undo always works

### M5: Keep and share
- Autosave, 16 boxes, creations as files over USB
- **Done when:** a file plays on one FM-1 what another was playing, and pulling the power mid-save loses nothing older

### M6: Public beta, then 1.0
- Settings, manual, first-use hints, installer page
- 5 to 10 outside testers, including complete beginners and at least one FM-1 with the newer flash chip
- **Done when:** the release checks below pass, then submit to The Firmware Hub

### After 1.0
QR sharing, Drift, simple drums, more rooms and cats, yarn-string patching, Bluetooth.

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
| It grows complicated | 28 sound and mischief knobs, plus the crew and the band, is a ceiling. Something new replaces something old |
| fm1-base changes under us | Pinned version, upgraded between stages |
| Someone's unit fails to save | fm1-base accepts both flash chips. Test both before 1.0 |

## 13. Still open

1. Real habits worth animating, for any of the four.
2. Whether your FM-1 has the older or newer flash chip. We find out in M0.
3. "Zoomies" does not appear in either FM-1 firmware list. We have not done a trademark search.
