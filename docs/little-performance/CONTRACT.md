# The room and the ending: what they do, and what they never do

In the ordinary build since 1.12.0-beta1: `app/trial.h` has `TRIAL_PERFORM 1`. It began as an experiment, and nobody has listened to its numbers yet. The code is `app/music/perform.h`; every line
below that says "always" or "never" is asked by `tests/perform_test.c` against the real `play.h` and `sound.c`, unless it says otherwise.

## Where they sit

The song decides who rests (`out`). You decide who is in bed (`bed`). ZOOMIES, the song's lift and the drop decide how much of each pattern is let through (`stir`).
The room is one more layer over those, kept in `music_t` beside them and never in `phrase_t`, which is what a creation, a box, undo and a caught time round are made of.

| | The song's arrangement | The room | The ending |
| --- | --- | --- | --- |
| Whose | the song's | yours | yours |
| Lasts | a part of the song | until you say back | one bar line and its last notes |
| Who it can silence | anybody but the last one playing | only who is playing when it begins. Never the tune | nobody: whoever plays, plays home |
| In a save, a box, undo, a shared link | the part it is in | never | never |
| Over MIDI | silence on that channel | the same | the last notes, each let go, then one Stop |

**Which wins.** A pet in bed stays in bed: the room never counts it and never wakes it. A pet the song has resting is not the room's to send away either. Among those who
are playing, the room is over the song. PLAY is over everything and never waits. A drop that comes through (REC) ends the room: everybody is back, which is what a drop is.
The song's own drop does not begin while the room or an ending is on, or in the two bars after the room, so that a return is heard as a return.

**What comes back.** Nothing is put back, because nothing was taken. The phrase goes on underneath as it would have, so "back" is the band as it is by then: with whatever
you turned, called, threw, caught or loaded in the meantime. `tests/perform_test.c` holds the phrase under a room that goes on and off at random against the same seed left
alone, step for step, in every place.

## The room

- **Asked for** with a depth, 1 to 4. It begins at once: the first one, two or three of the place's patterns that are not the tune, in the place's own order, wait; and less
  of what is left is let through (4, 10, 16, 16 off `stir`). At depth 4 only what holds each pattern together is let through at all.
- **The tune never waits**, whoever has it. In UNDER THE SOFA that is G.
- **Never empty.** If everybody who is up would wait, nobody does, and it is only quieter.
- **Whoever waits lets go** of what they hold: Mr. Pickles' chord, G's note. Inside and over MIDI.
- **A deeper or shallower one** while it is on takes effect at once, and is the same room: it is as old as when it first began.
- **A pet called up by hand** while the room is on plays, and that room does not send it away again.
- **Asked back**: everybody is there again on the next bar line that is at least a beat away. Until then more is let through step by step, up to a little more than
  there was (the place's `up`): that is the build. If the room lasted a bar or more, the landing is a little livelier for a few bars (the place's `land`).
- **Asked for again before that bar line**: the way back is called off, and it is the room again.
- **PLAY, a loaded creation, a new tune, undo that brings another tune, panic**: the room is gone with nothing left of it.

## The ending

- **Armed**, it aims at the next bar line that is at least a beat away. The band plays on until then. Asking again with "never mind" before the line calls it off.
- **On the line** everybody who is playing plays home once and holds it, as long and as hard as the place has it (2 steps in LASER POINTER, two bars in RAINY WINDOW).
  Whoever waits for the room, rests for the song or is in bed stays out: a quiet band ends quietly. What was already sounding from the bar before still sounds.
- **Then it stops**, a step after the last note was let go: every note off inside, every note off over MIDI, and after those one Stop. Following somebody else's clock,
  no Stop is sent, as PLAY sends none.
- **It stops on that bar line**: PLAY afterwards sends Start at once and goes on from there, with the same tune. (A stop by PLAY goes on from the middle of its bar.)
- **PLAY while it is armed or ringing** stops at once, as it always has. There is no state in which PLAY waits.
- **A drop's build on its way** when the ending lands: the ending takes the slam, and ends.
- **The tail** of the sound (echo, the room) is left alone: nothing is cut, and nothing is added.

## States, and how each is told

| State | On the FM-1's screen | On the audition page |
| --- | --- | --- |
| room on | `ROOM 2` and who waits, as it changes; on THE BAND's face for as long as it lasts; on every page the waiting pets' lights are dark | the button stays down; "Room 2: some of the band wait" |
| coming back | `COMING BACK, on the next bar line` | "coming back at the bar line, in 3 beats" |
| back | `EVERYBODY, the band is back` | "Everybody plays" |
| ending armed | `FINISH, on the next bar line. PLAY: now` | "Finish is armed … Never mind calls it off" |
| last notes | `LAST NOTES, PLAY: stop now` | "The last notes" |
| ended | `THE END, PLAY: on from this bar line` | "It ended. PLAY goes on from that bar line" |

Each of the device's lines is also spoken when the screen reader is on, by the same call that every other announcement uses. Nobody has listened to that with a screen
reader; the simulator only shows that the words are sent.

## The edges

| What happens | What it does |
| --- | --- |
| The same room asked twice | nothing the second time |
| Room and back, again and again, as fast as a hand can | each is honoured; a room shorter than a bar earns no lively landing; 6000 random asks leave no state that does not exist and no note on (`the_rest`) |
| Another room key tapped on THE BAND | that depth, at once. The same key again: back |
| The room on, and FX, HOME or a page change | it stays. White keys on the other pages are yarn, into the room |
| The room on, and PLAY | stopped; nothing of the room is left when it starts again |
| Two room buttons held on the audition page, set to "only while held" | as deep as the further; letting that one go is the room of the one still held |
| The browser page loses the keyboard or is hidden while a room is held there | it is let go of. A latched one stays |
| A clock from outside takes over, or goes away | the room and an armed ending go on, on the bar lines of whichever clock it is |
| Start, Stop or Continue from outside | a Stop ends both, at once. A Start begins from the top with neither on. A Continue after a Stop finds neither on; one that arrives while it plays changes nothing (read from `play.h`; the test sends Start and Stop) |
| Tempo turned while an ending is armed | it lands on the bar line, whenever that now is |
| The computer is slow to take MIDI, or unplugged | the last notes' offs wait their turn as every off does; the Stop is sent after them, or not at all if nobody is there |
| CHOP or SNAG held through an ending | it ends; twelve seconds later it is silent with the keys still down |
| Only the sound is loaded (a sound recipe) | nothing: the tune and the room play on (read from `app.c`, where a sound note moves knobs only; not tested) |
| A creation or a box is loaded, undo | the room and an armed ending are gone: it is another tune |
| Saved, boxed or read over USB while the room is on | the file is byte for byte what it is with no room (`tests/perform_test.py`, over USB in the simulator) |

## Ways in, in the experiment

- **Two MIDI controllers**, on any channel, USB or the jack: 20 is the room (0 back, 1 to 4 how deep), 21 the ending (64 and up: end; under: never mind). This is what
  the audition page uses, and any controller or DAW can.
- **PAWS ON's third face, THE BAND**: FX there goes NOT IN TIME, IN TIME, THE BAND. White 1 to 4 tapped are the room, which stays until the same key is tapped again; 13 to 16 tapped are the ending and tapped again never mind.
  Ask a cat has a card for each.

No existing key does anything new. SEL, REC, PLAY and the pets' keys are what they were.

## Three mappings, held against each other

The owner chose the third on 2027-01-01, and it is the one now built. The first was built before it; the second was only ever on paper.

| | THE BAND, held | Hold REC for the room, hold PLAY to finish | **THE BAND, tapped, and it stays** |
| --- | --- | --- | --- |
| Found by | the screen, FX, Ask a cat | nothing on the panel | the screen, FX, Ask a cat |
| Costs today's player | one more FX press to get round to NOT IN TIME | REC's drop could only start on the release; PLAY could no longer stop on the press | one more FX press |
| Yarn while the room is on | no: on PAWS ON the white keys throw none | yes | yes: HOME, and the keys are yarn |
| One hand | yes, and it is busy holding | yes, and it is busy holding | yes, and it is free |
| Its own fault | the room makes space and the hand that made it can't fill it | two of the most-used buttons change how they feel | a room can be left on and forgotten: off THE BAND only the dark lights say so |

The last cell is the thing to watch for when it is played: whether a room that was left on is noticed.

## What nobody knows yet

- Every number in `PERF` (the order, `up`, `land`, the hold, how hard) was written from the worlds' descriptions. Nobody has heard one of them.
- Whether four depths are four things or two.
- Whether the way back is heard as a build at all, in any place.
- Whether two bars of last chord in RAINY WINDOW is an ending or a wait.
- Anything about an FM-1: the packages are built and have never run on one.
