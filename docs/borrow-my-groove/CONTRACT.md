# Borrow my groove: what it does, and what it never does

A candidate for the next beta, in no release yet: `app/trial.h` has `TRIAL_GROOVE 1`, which is PAWS ON's fourth face, YOUR GROOVE, where whoever has the tune
answers. The second way below, where the low pattern answers, is only in the experiment's audition build (`TRIAL_GROOVE 2`, `tools/groove/audition.py`). The code is
`app/music/groove.h`, and the face is in `app/app.c` and `app/ui/room.h`. Every line below that says "always" or "never" is asked by `tests/groove_test.c` against the
real `play.h` and `sound.c`, or for the face by `app/tests/groove.txt` in the simulator, unless it says otherwise.

The owner reports that the experiment sounded great to him on the audition page and on an FM-1 (1 January 2027). That is his report, and all of it: which build it was, which FM-1, for how long, how busy the music was and what was plugged in are not known, and no blind-test score was kept. It was the experiment as it then was, asked for by controller 22, before the face below existed. I have not heard any of it.

## Where it sits

Like the room and the ending, it is over the music and never in it. It is 28 bytes in `music_t`, beside them, and nothing in `phrase_t`, which is what a creation, a
box, undo and a caught time round are made of. It writes no step, length, head or bed. So there is nothing to put back when it ends, and nothing to undo.

| | Today: the ball of yarn and Pancake's answer | Today: learning a tune | Borrow my groove |
| --- | --- | --- | --- |
| Needs | any key | three notes or more, not all one key, played twice | three taps, any key or keys |
| What is kept of you | the notes, as bounces; the last eight, said back once | the notes, as the tune | when you tapped, and nothing else |
| Who plays it | the yarn; Pancake | whoever has the tune, and the bass follows | one pet you chose, with its own notes |
| Lasts | eight bars of yarn | until another tune | eight bars, then given back |
| In a save | no (a caught time round is) | yes | never |

## The five things you do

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

## When your turn is over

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

## What a tap is

- **Quantized** to the sixteenth the instrument is on when the key goes down, as every key is today. Nothing finer is kept.
- **Which key** is not kept. A rhythm needs no notes. (The key still sounds its own note when you tap it.)
- **Repeated pitches** are therefore the ordinary case, and are what one finger on one key gives.
- **Chords and overlapping keys**: two keys on one step, or a handful at once, are one tap. A key held down is one tap, where it went down; letting go is nothing.
- **Velocity** is not asked. The FM-1's keys have none, and the page's pad has none.
- **What is leaned on** is therefore worked out: your first tap, and any tap on a beat. Those get the stronger note.
- **The most it takes**: more than ten taps in a bar (`GRV_MOST`) and every other step of each run is dropped, keeping what is leaned on. Sixteen in a bar come back
  as eight. At most 32 steps are ever kept: two bars.

## The answer

- **Way 1**: the chord's root where you lean, what the low pattern has on that step of its own elsewhere, each held until your next tap as far as the place holds its notes.
  Where the low pattern leads (UNDER THE SOFA) its notes are short ones, as it plays them there, whatever the gap.
- **Way 2**: the note the tune is on by then, or the last it had, fitted to the chord as it is. The notes still go where the tune goes. Only when is yours.
- **Always on your steps and no others**, the same every time round, for eight bars (`GRV_BARS`) from the bar line it began on. While a drop builds, the answer is
  silent as the patterns are, and its eight bars go on counting. Then the pet has its own pattern back, mid-tune, where the tune is by then.
- **Nobody else changes.** The other three patterns are step for step what the same seed left alone plays, in every place.
- **In key**: every note is one the place's scale and chord allow.
- **Truthful ownership.** It is the pet's notes and your timing, and the page says exactly that: "Pancake is playing your rhythm … Given back in 6 bars". Nothing
  says you wrote a tune, and nothing is saved as yours.

## Who is over whom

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

## What ends it

Leave; PLAY; Stop or Start from outside; a load; a new tune; the ending. After any of them the state is "not asked for", with no taps and no rhythm. On the face it
is then asked for afresh as soon as the band plays, so the face always means what it says: your turn, with nothing carried over.

## The face, and everything else on the instrument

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
taps the corner says "now rest: the answer comes on the bar". The rule itself is unchanged from the experiment: the last sixteenth before a bar line, free.

## HOME

HOME leaves: the room, GROOVE OFF, yarn. Nothing here is lost that HOME has to find. If you don't know what is going on: tap once and any answer stops; HOME and the
band is the band. PLAY twice is the band from a clean state. The face, Big controls and the audition page each say which of these states it is in, in words, all the
time.

## States, and how each is told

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

A screen reader is told the same words as the screen's two lines (`app_say`); nobody has tried it with one.

## What it does not do

No new sound, effect or voice. No microphone, no listening to audio. No drums. No MIDI out beyond the notes a pet already sends on its own channel. No new saved
format, flag or version. No key or button of the FM-1 does anything other than it did outside the one new face. No model of any kind: it is whole numbers and a few
loops the length of a pattern. Nothing you tap is kept after it ends, written to a file, or sent anywhere.
