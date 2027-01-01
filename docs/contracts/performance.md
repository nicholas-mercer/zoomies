# PAWS ON: bending, in time, the band, your groove

The four faces behind FX, what each promises, and what none of them ever does: nothing here is kept in a box, a link or undo. Code: `snd_lean` in `app/sound/sound.c`, `app/sound/timed.h`, `app/sound/punch.h`, `app/music/perform.h`, `app/music/groove.h`. Tests: `tests/lean_test.c`, `timed_test.*`, `punch_test.c`, `perform_test.*`, `groove_test.*`.

## The four faces

| Press | What happens |
| --- | --- |
| FX, FX (or hold black key 11) | PAWS ON: WOBBLE, SHINE, BLOOM, PUMP. Not in time |
| FX again | IN TIME: PULSE, SWELL, CHOP, SNAG on the same keys. A key that is held is let go of |
| FX again | THE BAND: ROOM on white 1 to 4, FINISH on 13 to 16 |
| FX again | YOUR GROOVE: every white key is a tap |
| FX again | Back to the first |
| HOME, or another page's button | Out. The face you were on is remembered until you switch off |

On PAWS ON, holding FX does not change whose notes from outside count. It does on every other page.

## In time: PULSE and SWELL

### The two

**PULSE**, against WOBBLE. The filter is brightest on every beat and darkest between them. Slower than 89 BPM it opens twice a beat, so that it stays near WOBBLE's two a second. WOBBLE runs by itself at about two a second, wherever the beat is. WOBBLE also speeds up the place's own LFO. PULSE leaves that alone, so that is a second difference between them.

**SWELL**, against SHINE. The filter opens a little at once, then further until a bar line, while echo and room grow. On the bar line the echo and room drop away in about 60 ms, and it stays open for as long as you hold it. SHINE is open after a fifth of a second.

**No echo throw, because it wouldn't be one.** All the sound goes into the echo all the time, and ECHO turns up what comes out of it and how much goes round again. So turning it up for a moment uncovers echoes of everything from before, and turning it down cuts them off. A real throw sends one note in and lets it ring. That needs another way into the echo, which is a new effect. PUMP isn't here either: it ducks on the beat already.

### What they promise

| When | What happens |
| --- | --- |
| Press | It begins at once, always. Nothing is armed and nothing waits. SWELL has gone more than an eighth of its way after 0.12 s; PULSE more than 80% after a quarter of a second |
| Which bar line | The next one, or the one after if that is less than a beat away. So SWELL takes one beat to five |
| Let go, before the bar or after | Home from wherever it is, as smoothly as WOBBLE and SHINE go. The bar line that was meant does nothing |
| Press again before it's home | It starts from there, without a step, and aims at a new bar line |
| Another key of the same four | Further, or less far. Not a new press |
| Several at once | Each by itself, with BLOOM and PUMP too |
| The tempo changes, or a clock takes over, wobbles or is lost | It arrives where the music's bar line is by then. PULSE stays on the beat, once or twice as it was when pressed |
| Start from other gear, in the middle | The music goes back to its first bar, so the bar line that was meant isn't coming. Both go home, and wait for a new press |
| Stop, or PLAY | Home. Continue or PLAY again doesn't bring it back |
| Pressed while nothing plays | Nothing, then or later. There is no beat to be in time with. **WOBBLE and SHINE do work then** |
| HOME, black key 11, another vibe, undo, a box, a tune from a computer, the window losing focus | The key counts as let go of, by the same code as for the four there are |
| A knob meanwhile | That is a knob, and it's what you come back to |
| Saves, links, MIDI, undo, what Pancake learns | Nothing of it is in any of them |

A bar is 16 steps, and a beat 4, counted by the music itself (`mus.now` in `app/play.h`), not by a clock on the wall. It is looked at every 32 frames, 0.7 ms.

**A clock from outside has no bars in it.** Only Start says where one begins. Join a drum machine that is already running, and SWELL arrives on Zoomies' bar line, which may be the machine's second beat.

**The screen says nothing about when.** The names are PULSE and SWELL, and that's all.

## In time: CHOP and SNAG

### The two

Both are on the IN TIME face, where the beat is known, on the keys BLOOM and PUMP have when it is off.

#### CHOP, white 9 to 12

The tune, the sparkles and the chords are cut to pieces on the music's own grid. The echoes and the room ring on through the gaps.

| Key | Pieces | How deep |
|---|---|---|
| 9 | eighths | 65% |
| 10 | eighths | all the way |
| 11 | sixteenths | all the way |
| 12 | thirty-seconds | all the way |

#### SNAG, white 13 to 16

What was just played is caught and goes round while the key is down. G plays on under it.

| Key | What goes round |
|---|---|
| 13 | the last beat |
| 14 | half a beat |
| 15 | a quarter |
| 16 | an eighth |

### The contract

| | CHOP | SNAG |
|---|---|---|
| **Begins** | Within 10 ms of the key. Its grid is the music's ticks, so a piece always begins on a beat or a division of one | At once. What goes round is what ended when the key went down |
| **What it acts on** | The band above about 150 Hz, before the echo and the room | The same band, after them |
| **What it never touches** | Everything under about 150 Hz: G's low end, and the low notes of the others | The same. G's whole part plays on |
| **Depth** | By key, above | Length by key, above. At the press, from the tempo then |
| **Another key of the same four** | Changes at once | From the next time round |
| **Both at once, or with PULSE and SWELL** | Yes; they don't know of each other | Yes |
| **Held again while it is going home** | Goes on from where it is | Catches anew |
| **Let go** | Open again within 40 ms | The band is back within 6 ms. What was caught comes round once more as the place's own echo, as loud as ECHO has it, and fades as an echo does |
| **A knob turned while held** | The knob does what it does; nothing here reads or holds a knob | The same |
| **PLAY stops the music** | Let go of within 200 ms. PLAY again with the key still down: nothing, until it is pressed again | The same |
| **From the top, or a jump in the clock** | Let go of: the beat that was meant is gone | The same |
| **Another page, HOME, another place, a box, undo** | `app.c` lets go of every PAWS ON key first, as it always did | The same |
| **FX while held** | It goes home; the key that is down is BLOOM's from the next press | The same, PUMP's |
| **Panic, or a new creation** | Off, and whatever is held has to be pressed again | The same |
| **External clock** | Its grid is the ticks the clock gives. A tempo that moves is followed | Its length is from the tempo at the press, and doesn't bend while held |
| **A key-up that never comes** | The same as any PAWS ON key: leaving the page, HOME or PLAY ends it. In the browser, a window that loses the keyboard lets every key go | The same |
| **In a save, a file, a link, a recipe, a learned phrase, undo** | No. It moves no setting and is part of nothing that is kept | No |

**There is no base sound to go back to**, because neither gesture moves a setting. Each holds one gain, and letting go lets the gain go. So "back to where the knobs are
now" is true by construction, whatever was turned meanwhile.

#### SNAG, exactly

It has no memory of its own.

- **What it reads:** the echo's left memory (`echo_l`): one second of the band above 150 Hz, both sides summed to one, half the sample rate, 16 bits. This is the echo's
  own input, so what goes round includes the echoes that were sounding.
- **Whose it is:** the audio interrupt's, as the echo is. Nothing else reads or writes it.
- **While held, nothing is written there.** The echo stops taking in sound, and what it was saying dies away under the stretch in a few milliseconds. The room goes on, fed by what goes round. Letting go, it writes on from the very
  place it stopped.
- **Where the stretch is:** the frames that end where the echo's write position was at the press. So it is always the most recent sound, and never reaches past
  what the memory holds.
- **How long:** a beat at the tempo of the press, or a half, quarter or eighth of one. If a beat is longer than the memory can hold (under about 60 BPM), it is halved until
  it fits. Never shorter than 9 ms.
- **The seam:** the last 2 ms of the stretch are faded into what came before it, so going round is not a click.
- **Channels:** one. What went round is in the middle. The live band makes way for it completely, so the picture narrows while it is held.
- **Level:** as it was stored: as loud as the band's middle was. Measured, holding it changes the whole by −2.2 to +1.4 dB across all nine places.

## THE BAND: the room and the ending

### Where they sit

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

### The room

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

### The ending

- **Armed**, it aims at the next bar line that is at least a beat away. The band plays on until then. Asking again with "never mind" before the line calls it off.
- **On the line** everybody who is playing plays home once and holds it, as long and as hard as the place has it (2 steps in LASER POINTER, two bars in RAINY WINDOW).
  Whoever waits for the room, rests for the song or is in bed stays out: a quiet band ends quietly. What was already sounding from the bar before still sounds.
- **Then it stops**, a step after the last note was let go: every note off inside, every note off over MIDI, and after those one Stop. Following somebody else's clock,
  no Stop is sent, as PLAY sends none.
- **It stops on that bar line**: PLAY afterwards sends Start at once and goes on from there, with the same tune. (A stop by PLAY goes on from the middle of its bar.)
- **PLAY while it is armed or ringing** stops at once, as it always has. There is no state in which PLAY waits.
- **A drop's build on its way** when the ending lands: the ending takes the slam, and ends.
- **The tail** of the sound (echo, the room) is left alone: nothing is cut, and nothing is added.

### States, and how each is told

| State | On the FM-1's screen | On the audition page |
| --- | --- | --- |
| room on | `ROOM 2` and who waits, as it changes; on THE BAND's face for as long as it lasts; on every page the waiting pets' lights are dark | the button stays down; "Room 2: some of the band wait" |
| coming back | `COMING BACK, on the next bar line` | "coming back at the bar line, in 3 beats" |
| back | `EVERYBODY, the band is back` | "Everybody plays" |
| ending armed | `FINISH, on the next bar line. PLAY: now` | "Finish is armed … Never mind calls it off" |
| last notes | `LAST NOTES, PLAY: stop now` | "The last notes" |
| ended | `THE END, PLAY: on from this bar line` | "It ended. PLAY goes on from that bar line" |

Each of the device's lines is also sent to the screen reader, by the same call that every other announcement uses (`app_say`).

### The edges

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

## YOUR GROOVE

PAWS ON's fourth face, where whoever has the tune answers your rhythm. The code is `app/music/groove.h`, and the face is in `app/app.c` and `app/ui/room.h`. Every line below that says "always" or "never" is asked by `tests/groove_test.c` against the real `play.h` and `sound.c`, or for the face by `app/tests/groove.txt` in the simulator, unless it says otherwise.

### Where it sits

Like the room and the ending, it is over the music and never in it. It is 28 bytes in `music_t`, beside them, and nothing in `phrase_t`, which is what a creation, a
box, undo and a caught time round are made of. It writes no step, length, head or bed. So there is nothing to put back when it ends, and nothing to undo.

| | Today: the ball of yarn and Pancake's answer | Today: learning a tune | Borrow my groove |
| --- | --- | --- | --- |
| Needs | any key | three notes or more, not all one key, played twice | three taps, any key or keys |
| What is kept of you | the notes, as bounces; the last eight, said back once | the notes, as the tune | when you tapped, and nothing else |
| Who plays it | the yarn; Pancake | whoever has the tune, and the bass follows | one pet you chose, with its own notes |
| Lasts | eight bars of yarn | until another tune | eight bars, then given back |
| In a save | no (a caught time round is) | yes | never |

### The five things you do

1. **Enter.** Go to PAWS ON's fourth face: FX until the screen says YOUR GROOVE (from the room, five presses: SPACE, PAWS ON, IN TIME, THE BAND, YOUR GROOVE), or
   hold black key 11 and press FX until it does. On the Play page's Big controls: "Your rhythm". There is one way: whoever has the tune answers. While the band naps
   it is not on, since there are no bar lines to answer on; a tap on the face wakes them and is the first tap.
   *In the audition build only:* controller 22 at 1 asks for the low pattern's way and at 2 for the tune's.
2. **Contribute.** Tap white keys. Each sounds once, at once, as it does today, and is written down as a step. It does not bounce, hang, go into a caught tune, or
   reach what Pancake answers and learns.
3. **Hear.** Leave the end of a bar free. On that bar line the pet begins, on your steps, for eight bars.
4. **Refine.** Tap again, any time. The answer stops there and it is your turn; what you tapped in the last two bars is still yours to add to. Asking for the other
   way during an answer moves the same rhythm to the other pet from the next step.
5. **Leave.** HOME, FX on round to the first face, any other page's button, or black key 11 let go if that is what holds the face. On Big controls: Leave, another
   face, or shutting "Shape a performance". Or any of the things under "What ends it". The band is what it would have been, and the white keys are yarn again.

### When your turn is over

Not a timer. On a bar line, if both hold:

- the last sixteenth before it was left free: your last tap is two steps or more before the line (`GRV_REST`), and
- there are three taps or more (`GRV_LEAST`) in the two bars before it.

Then what is answered is those two bars:

- **One bar of taps** is a one-bar rhythm, repeated.
- **Taps in both bars** are a two-bar rhythm.
- **A lead-in**: taps only on the last two sixteenths of the bar before, and then a bar, are one bar with its lead-in where it would be next time round.
  Unless folding it in leaves fewer than three: then it is two bars, as it was tapped.
- **A long pause** costs nothing but age: taps more than two bars old are forgotten. Thinking before the first tap, or for a bar in the middle, is allowed.
- **Sparse input**: three taps are a rhythm. Two are not, and nothing answers; they wait for a third for as long as they are less than two bars old.
- **A tap on the last sixteenth** keeps the turn yours for another bar.

### What a tap is

- **Quantized** to the sixteenth the instrument is on when the key goes down, as every key is today. Nothing finer is kept.
- **Which key** is not kept. A rhythm needs no notes. (The key still sounds its own note when you tap it.)
- **Repeated pitches** are therefore the ordinary case, and are what one finger on one key gives.
- **Chords and overlapping keys**: two keys on one step, or a handful at once, are one tap. A key held down is one tap, where it went down; letting go is nothing.
- **Velocity** is not asked. The FM-1's keys have none, and the page's pad has none.
- **What is leaned on** is therefore worked out: your first tap, and any tap on a beat. Those get the stronger note.
- **The most it takes**: more than ten taps in a bar (`GRV_MOST`) and every other step of each run is dropped, keeping what is leaned on. Sixteen in a bar come back
  as eight. At most 32 steps are ever kept: two bars.

### The answer

- **Way 1**: the chord's root where you lean, what the low pattern has on that step of its own elsewhere, each held until your next tap as far as the place holds its notes.
  Where the low pattern leads (UNDER THE SOFA) its notes are short ones, as it plays them there, whatever the gap.
- **Way 2**: the note the tune is on by then, or the last it had, fitted to the chord as it is. The notes still go where the tune goes. Only when is yours.
- **Always on your steps and no others**, the same every time round, for eight bars (`GRV_BARS`) from the bar line it began on. While a drop builds, the answer is
  silent as the patterns are, and its eight bars go on counting. Then the pet has its own pattern back, mid-tune, where the tune is by then.
- **Nobody else changes.** The other three patterns are step for step what the same seed left alone plays, in every place.
- **In key**: every note is one the place's scale and chord allow.
- **Truthful ownership.** It is the pet's notes and your timing, and the page says exactly that: "Pancake is playing your rhythm … Given back in 6 bars". Nothing
  says you wrote a tune, and nothing is saved as yours.

### Who is over whom

- **A pet you sent to bed** answers nothing: the rhythm is listened to and kept, and if you get the pet up inside the eight bars it plays what is left of them.
- **A pet waiting for the room** answers nothing, in the same way. The room is over this.
- **A pet only resting for the song** comes in to answer. (A decision to listen to: it is the one place this wakes somebody.)
- **The ending**: armed, it plays home on its bar line as always, and that is the end of this too. Asked for or tapped while the last notes ring: nothing.
- **Capture** (a caught time round): taps while this is asked for do not go into it, and a time round in which a note of an answer sounded is marked as not whole, even if the answer was stopped a moment later, so an answer is never caught as the tune.
- **PLAY** never waits. Stop, and all of it is gone: state, taps and answer.
- **A Stop or Start from outside, another creation loaded (an undo that brings one back is that), a new tune, panic**: the same. **No answer is ever kept to begin after any of these.**
- **Following an outside clock**: bar lines are the clock's, so the answer is on them. Nothing here has a clock of its own. (By reading: the test sends Start and
  Stop from outside, not a running clock. Panic and undo are by reading too: both go through the same stop and load that are tested.)
- **A sound-only change** (a recipe, the reference sound) touches none of it: it is not in the music. The answer goes on, on the same steps, to its eighth bar.

### What ends it

Leave; PLAY; Stop or Start from outside; a load; a new tune; the ending. After any of them the state is "not asked for", with no taps and no rhythm. On the face it
is then asked for afresh as soon as the band plays, so the face always means what it says: your turn, with nothing carried over.

### The face, and everything else on the instrument

| | On YOUR GROOVE |
| --- | --- |
| White keys | Taps. They sound as keys do, bend nothing, throw no yarn, and teach nobody a tune |
| FX | On to the first face, which leaves |
| HOME, and every other page's button | As everywhere: the room, or that page. Leaving the face is leaving the groove |
| Black key 11 | If it is what holds PAWS ON up, letting go leaves. Held on the face, a white key is still a tap |
| GLO held (ask a cat) | Opens help over the face without leaving it. A key touched there is explained, not tapped: the card is the face's own. GLO again: back, still on |
| PLAY | Stops at once; nothing of a rhythm is left. PLAY again: your turn, from nothing |
| SEQ (catch) | Catches the tune as it is without the answer. An answer is never a caught tune, a box, a link or an undo |
| ROOM and FINISH | They are on THE BAND, one FX press back, which leaves this face. A room that is on stays on here; the tune never waits in a room, so the answer has it. If whoever has the tune is in bed, or waits its turn in the song, nobody answers and the screen says so. A finish from outside (controller 21) ends an answer with the music |
| Knobs, SAVE, REC, ARP, the other black keys | What they are on PAWS ON's other faces. A new tune (ARP) ends an answer |
| Notes from outside | If they are let in (FX held, on another page), each is a tap, as a white key is |
| Clock, Start and Stop from outside | Start and Stop end it, as PLAY does. Led by a clock, bar lines are the clock's |
| Controller 22 | Anything above 0 asks, 0 leaves, on any page. Off the face the instrument's own screen does not say it is on; Big controls do. The face takes it over: leaving the face ends it |

Nothing was moved: every key and button does what it did on every other page and face, and the holds behind SEL are where they were.

**The pause, in the face's own words.** The screen draws the bar as sixteen steps and the last one hollow, with "Leave the last step free" under it; after three
taps the corner says "now rest: the answer comes on the bar". The rule: the last sixteenth before a bar line, free.

### HOME

HOME leaves: the room, GROOVE OFF, yarn. Nothing here is lost that HOME has to find. If you don't know what is going on: tap once and any answer stops; HOME and the
band is the band. PLAY twice is the band from a clean state. The face, Big controls and the audition page each say which of these states it is in, in words, all the
time.

### States, and how each is told

| State | On the FM-1's screen, on the face | On Big controls | On the audition page |
| --- | --- | --- | --- |
| not asked for | not this face: the ordinary instrument | "It's off, and the keys are notes." | "Choose who answers, then tap a rhythm." |
| your turn, no taps | YOUR GROOVE, the bar, "tap 3 or more, then rest. HOME: exit" | "Your turn. Tap three times or more, then stop for a moment…" | "It is your turn. Tap a rhythm. Take your time." and the rule |
| your turn, taps | the tapped steps light; under three "3 taps or more, then rest", then "now rest: the answer comes on the bar" | the same line | "Listening: 4 taps so far." |
| answering | *PANCAKE HAS IT*, "these are your steps", the steps, "6 bars left. Tap: your turn. HOME: exit" | "Pancake is playing your rhythm. 6 bars left…" | "The band's turn. Pancake is playing your rhythm…" |
| given back | GIVEN BACK, "the tune is its own again. Tap for more" | "Your turn…" | your turn |
| the pet can't answer | NOBODY ANSWERS, and "Pancake is in bed: nobody answers" (or "waits") | who it is, and what to do | who it is and why |
| the band naps | "napping. A tap wakes them" | "They're napping. A tap wakes them, and is your first." | the panel is off, and says to press PLAY |
| left | GROOVE OFF, "the white keys are notes again" | "It's off, and the keys are notes." | "Choose who answers…" |

A screen reader is sent the same words as the screen's two lines (`app_say`).

### What it does not do

No new sound, effect or voice. No microphone, no listening to audio. No drums. No MIDI out beyond the notes a pet already sends on its own channel. No new saved
format, flag or version. No key or button of the FM-1 does anything other than it did outside the one new face. No model of any kind: it is whole numbers and a few
loops the length of a pattern. Nothing you tap is kept after it ends, written to a file, or sent anywhere.
