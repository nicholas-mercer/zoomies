# Twenty-five other FM-1 firmwares

A **representative research cohort**, not a top 25. Read on 29 December 2026.

## How they were chosen

The Firmware Hub's [catalogue](https://thefirmwarehub.com/catalog.json) listed 670 FM-1 entries that day. I looked for ones that make music by themselves, answer the player, help with harmony, or have an unusual sound idea, and skipped trackers, drum machines and general workstations. Stars and promotion didn't count. Closed firmware was left out because there was nothing primary to read.

Several share an ancestor (AMB-1, then DUB-1, then NACHTFAHRT). One is here only when its own documents show a different musical idea.

**Evidence.** Almost everything below is a **documented claim**: the project's own README, manual or design notes. I didn't install, play or listen to any of them. Only PurpleMonkey's behaviour was checked in **source**. "For Zoomies" is my **inference**. Versions and dates are the catalogue's; where a README gives another, both are shown.

"Effort" is how much a player must learn before it does something good, as the documents describe it.

## Firmwares that answer or develop

| Project | What it is | The mechanism that matters | What the player does | Effort | For Zoomies |
| --- | --- | --- | --- | --- | --- |
| [NACHTFAHRT](https://github.com/FartyPants/fm1-nachtfahrt) 1.0.2, 15 Nov | Night-drive generative synth | Three or more notes and a pause become the theme. The lead answers in your rhythm, then strays over minutes and comes back at turning points | Play a phrase, wait | Low | **High.** The clearest example of a player's phrase becoming the piece |
| [GIO-1](https://github.com/GuinanNo1/fm1-gio) 0.3.3-beta, 23 Dec | Disco-style song machine, from AMB-1 | Same idea inside a song form, with a motif and an answer. Hold a section or skip on | Play a call, steer sections | Medium | **High.** Song form and theme together |
| [Seamonster Choir](https://github.com/cofab-apps/abyss-1) 2.8.0-beta (README 2.8.2), 4 Dec | Singing creatures | Call & Answer: a creature replies in your rhythm in bar two | Sing to them | Low | **High.** The nearest in character: animals that reply |
| [PurpleMonkey](https://github.com/Quixotic7/PurpleMonkeyFM1) 0.12, 8 Nov | A toy for toddlers | The pet sings your key back a bar later, softly, where it was played. **Source:** `pm_engine.h` | Press anything | Very low | **High.** Shows how little a reply needs |
| [FM1 Dark](https://github.com/cindulasai/fm1-dark) 0.16.1 (README says 1.0 and 1.1), 11 Dec | Dark drones and long journeys | Movements of 20 to 40 minutes. A motif may change in at most a third of its steps, then returns. A chord loop leaves home by up to two chords. A script measures how much repeats | Choose a scene, steer | Medium | **High.** Bounded change, and measuring repetition. Part of this is a design proposal |
| [MIN-1](https://github.com/Reytian/fm1-min1) 0.2.2, 5 Nov | Minimalist process music | Figures grow and shrink by a note. Parts come and go one at a time. One button rolls an idea, another goes back | Start a process, nudge it | Medium | **High.** Change you can follow by ear |
| [MANIFOLD](https://github.com/stets43/Manifold) 1.4.0, 20 Dec | Notes on a map in pure tuning | Recall carries on the player's own phrases with a statistical model of them. A seed is a piece you can share | Steer over the map | High | Medium. The recall idea, not the map |
| [Ombak](https://github.com/MadMooneyham/Ombak) 1.3, 23 Nov | An ensemble with a core melody | You play the core; the others elaborate towards your **next** note and take over when you rest | Play slowly | Medium | **High.** Players heading somewhere together |

## Slow, evolving and ambient

| Project | What it is | The mechanism that matters | What the player does | Effort | For Zoomies |
| --- | --- | --- | --- | --- | --- |
| [AMB-1](https://github.com/charlesvestal/fm1-amb) 1.3.3, 29 Nov | Tape-loop ambient | Bells on loops of 13, 17, 23 and 29 beats. A chord drifts. REC freezes chord and room while bells go on. Hold a button for help | Add and remove notes | Low | High. Unequal loops; help on a hold |
| [PaperLagoon](https://github.com/hacha/paperlagoon) 1.2, 21 Dec | A world you influence | Keys don't play notes, they sway a hidden state that fades over minutes. In one place a motif is written a note at a time, heard whole, then erased | Offer, wait | Medium | High. Influence with a memory |
| [SAMSARA](https://github.com/tomorrowsman/fm1-samsara) 1.0.0, 17 Nov | Slow weather, from AMB-1 | The whole ebbs near silence and returns. Drift at nothing holds it still | Little | Low | Medium. Silence as part of the form |
| [Shorelines](https://github.com/MisterRaw/shorelines) 1.0.1, 2 Dec | A shore that plays, from AMB-1 | A breaking wave can bring the next chord; bells answer the birds | Listen, choose a place | Low | High. An event you can see causes a musical one |
| [ZEN-1](https://github.com/aceyprime/zen-1) 1.2 (README 1.0), 21 Oct | A garden on screen | What happens on screen is the notes. Ebb, flow and rests | Watch, nudge | Low | Medium. Zoomies already does this with its room |
| [Penumbra](https://github.com/MadMooneyham/Penumbra) 1.14, 30 Nov | Scenes to travel through | What you throw while holding drifts back. Loops are stored as scale steps, so they follow the scene | Perform changes | Medium | Medium. "Come back by itself" as a performance idea |
| [Unholy Union](https://github.com/actuallysparky/FM-1-Unholy-Union-generative-drone-firmware) 0.2.3 (README 0.2.4), 13 Oct | Generative drones | Roll an arrangement, keep it or let it evolve every 2 to 32 bars. One-step undo | Roll, judge | Medium | Medium. Confirms roll, keep, undo |
| [Bunker Evolved](https://github.com/kidbee85-beep/bunker-evolved) 1.0.0, 17 Oct | Mutating loops | Seven bounded mutations, a lock, exact one-step undo. One core by default | Mutate, lock | Medium | Medium. Named, bounded changes |

## Harmony and form

| Project | What it is | The mechanism that matters | What the player does | Effort | For Zoomies |
| --- | --- | --- | --- | --- | --- |
| [Tuna](https://github.com/delirioux/tuna) 1.4.1, 26 Dec | Pieces in composers' styles | Every piece has a short code and a link that plays it in the browser. A long energy arc. Radio | Pick, freeze, listen | Low | High, for sharing as much as music |
| [David's choirs](https://github.com/crystalin/fm1choirs) 0.1.0, 5 Dec | Harmonises what you play | Voices move by small steps and avoid repeating themselves; followers enter a little late | Play a line | Medium | High. Smooth voice leading at small cost in notes |
| [ChoralRoot](https://github.com/Quixotic7/ChoralRootFM1) 0.47, 15 Dec | Chord companion | One hand picks roots, the other shapes the chord | Play chords | Medium | Low. A good tool with another purpose |
| [FoMni](https://github.com/charlesvestal/fm1-fomni) 0.5.1, 29 Nov | Strummed chords | Ringing strings either keep the old chord or follow the new one | Choose, strum | Low | Medium. What to do with notes still ringing |
| [Berlinan](https://github.com/jiripisa/fm1-berlinan) 0.5.1, 27 Oct | MIDI-only Berlin-school sequencer | Unequal loops earn their changes. Tests compare every event with a reference engine | Set loops going | High | Medium. The test method |
| [ÓRBITA](https://github.com/drophlex/ORBITA) 2.0.17, 26 Dec | Rhythms drawn as orbits | One knob glides the whole sound between scenes. EVOLVE never strays far. Some of it is web or plugin only | Turn a few knobs | Medium | Medium. Bounded wandering, as Zoomies has |

## Sound first

| Project | What it is | The mechanism that matters | What the player does | Effort | For Zoomies |
| --- | --- | --- | --- | --- | --- |
| [FRASIL](https://github.com/styvesgoupil/frasil) 3.5 (README 3.4), 8 Dec | Frozen drones | Latched notes never change; freeze and shimmer around them. Chance only where allowed. **Has a community library**: see [SHARING.md](SHARING.md#what-others-do) | Latch, shape | Medium | High for sharing. Its freeze is not one to repeat |
| [Niagara Drift](https://github.com/evanyerburgh/niagara-drift) 0.5, 13 Dec | Drones shaped by gesture | A gesture fades as slowly as you made it. Sympathetic strings on the second core | Press and hold | Medium | Medium. A second-core effect exists on this chip |
| [TOMBA-1](https://github.com/pour-over/tomba-fm1) 1.3.3, 11 Dec | Cavernous drone | A key moves the chord note by note, shared notes stay. 7 seconds of its own past at 11 kHz feeds a cloud of grains | Move slowly | Low | Medium. A long memory is possible at a low rate |

That's 25.

## What they have in common, and don't

1. **Answering the player is established.** At least four document it (NACHTFAHRT, GIO-1, Seamonster Choir, PurpleMonkey). Zoomies can't call it new. None of the ones I read gives the reply to four characters who disagree.
2. **The strong ones limit change and return.** FM1 Dark's third of the steps, Tuna's arc, MIN-1's one note at a time. Zoomies returns but never leaves.
3. **Smooth harmony is cheap in notes.** Shared tones stay, others move a step.
4. **A browser version is normal here**, not a distinction.
5. **Nobody I read ties an audio effect to the moment the music repairs itself.** That is a gap in what I read, not proof that it's new.

## Looked at and left out

| Project | Why |
| --- | --- |
| [AISLING](https://github.com/stephencummins/fm1-aisling) 1.13.1 | Interesting, but built on NACHTFAHRT; counting both would pad the list. Its editor is noted in SHARING.md |
| [Aurora](https://github.com/andrewdamelio/aurora-fm1) 1.4 | The README is a few lines, so claims about its returning motif couldn't be checked |
| [MODELAR](https://github.com/hirakos999/MODELAR), [ARTIHIVE](https://github.com/KHAVld/ARTIHIVE), [Arcturus S6](https://github.com/zeptosecond-dsp/Arcturus-S6) | Read; mostly gesture, layering or modulation, which Zoomies doesn't need |
| DUB-1, LOOM-8, After Images, Somewhere Else, Mutable Dreams, Arctic Scream and others | Opened, not studied closely enough to describe |
| SHRUB ([site](https://shrub.audio/)), FM-1+VA | Closed. SHRUB's own page describes a cut-down Serum with a browser editor. FM-1+VA was only seen through other sites |

## Nearby instruments that are not FM-1 firmware

| Instrument | Hardware | Idea | Source |
| --- | --- | --- | --- |
| Marbles | Eurorack module | DÉJÀ VU: how likely each random choice is to reuse an earlier one, separately for time and pitch | [Manual](https://pichenette.readthedocs.io/en/latest/modules/marbles/manual/) |
| Turing Machine | Eurorack module | A random loop that can be locked, or allowed to slip slowly | [Its repository](https://github.com/TomWhitwell/TuringMachine) |
| awake | norns | Two loops of different lengths; one transposes the other | [Source, header](https://github.com/tehn/awake) |
| Plinky | Its own touch synth | Per-parameter randomness, latched arpeggios, Euclidean rhythm | [Manual](https://plinkysynth.com/docs/manual), searched rather than read through |

Marbles is the useful one: "how much does it repeat itself?" is a better question than "how random is it?". Zoomies answers it with Zed.
