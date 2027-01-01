# Borrow my groove: what it does, and what it never does

An experiment: `app/trial.h` has `TRIAL_GROOVE 0`, and the ordinary build has none of this. The code is `app/music/groove.h`. Every line below that says "always" or
"never" is asked by `tests/groove_test.c` against the real `play.h` and `sound.c`, unless it says otherwise. Nobody has listened to any of it.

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

1. **Enter.** Ask for a way: 1, whoever has the low pattern answers; 2, whoever has the tune. Only MIDI controller 22 asks (0, 1, 2; any other value is ignored), on
   the audition page or from any controller. Asked of a band that naps, nothing happens: there are no bar lines to answer on.
2. **Contribute.** Tap white keys. Each sounds once, at once, as it does today, and is written down as a step. It does not bounce, hang, go into a caught tune, or
   reach what Pancake answers and learns.
3. **Hear.** Leave the end of a bar free. On that bar line the pet begins, on your steps, for eight bars.
4. **Refine.** Tap again, any time. The answer stops there and it is your turn; what you tapped in the last two bars is still yours to add to. Asking for the other
   way during an answer moves the same rhythm to the other pet from the next step.
5. **Leave.** Controller 22 at 0, or any of the things under "What ends it". The band is what it would have been.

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

Leave; PLAY; Stop or Start from outside; a load; a new tune; the ending. After any of them the state is "not asked for", with no taps and no rhythm.

## HOME

Nothing here is lost that HOME has to find. If you don't know what is going on: tap once and any answer stops; ask to leave and the band is the band. PLAY twice is
the band from a clean state. The audition page says which of these states it is in, in words, all the time. If the instrument is on a page where the white keys
are not the ball of yarn, a tap would be something else, so the pad is off and the panel says: press HOME there to tap.

## States, and how each is told

| State | On the audition page | On an FM-1 |
| --- | --- | --- |
| not asked for | "Choose who answers, then tap a rhythm." | nothing: the ordinary instrument |
| your turn, no taps | "It is your turn. Tap a rhythm. Take your time." and the rule | nothing (no screen work was done) |
| your turn, taps | "Listening: 4 taps so far." | nothing |
| answering | "The band's turn. Pancake is playing your rhythm. 6 steps over one bar. Given back in 6 bars." | nothing |
| the pet can't answer | who it is and why (in bed, or waiting for the room) | nothing |
| the band naps | the panel is off, and says to press PLAY | as today |

## What it does not do

No new sound, effect or voice. No microphone, no listening to audio. No drums. No MIDI out beyond the notes a pet already sends on its own channel. No new saved
format, flag or version. No change to any key, page or screen of the FM-1, to the Play page, or to Big controls. No model of any kind: it is whole numbers and a few
loops the length of a pattern. Nothing you tap is kept after it ends, written to a file, or sent anywhere.
