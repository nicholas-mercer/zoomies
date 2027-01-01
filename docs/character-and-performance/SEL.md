# SEL as a modifier: looked at, not built

The idea: hold SEL and turn a knob, or press a key, for a second function. More reach without more pages.

**Decision: not in this sprint.** It can be made to work, but only by changing something players already know, and that is the owner's call. What follows is what
SEL does now, where a modifier would collide, and one proposal that could be said yes or no to.

## What SEL does today

| | |
|---|---|
| Press | THE CREW (how loud each pet is). Again: THE HOUSEHOLD. Again: HOUSE RULES. It acts **when it goes down** |
| Hold 1.2 s | Moods in the music, or only for show. It then jumps to THE HOUSEHOLD and says which |
| With GLO held | GLO explains SEL and nothing else happens |
| In the browser | The on-screen SEL button. A click is a press and release, so a hold needs the mouse held |

Other holds that are already taken: FX (whose notes from outside count), PLAY (how it starts), SEQ, HOME (undo, then everything afresh), REC/ARP, each pet's own
key on THE BAND, a box, and GLO, which is already a modifier: held, it turns whatever is touched into a question.

## Where a modifier collides

1. **The press acts on the way down.** Holding SEL to reach a knob would first change the page, so the knobs under the hand are no longer the ones that were being
   looked at. A modifier needs SEL to act on release instead. That makes every page change by SEL feel a little later than today.
2. **The hold is taken.** Hold SEL for the time it takes to find a knob, and the moods switch. The switch would have to be cancelled the moment a knob moves, or
   move somewhere else. It already has a second home: HOUSE RULES shows and sets it.
3. **GLO is the modifier people have learned.** Two buttons that both mean "hold me and touch something" need to look different on the screen, or the wrong one
   gets held.
4. **The four knobs have no spare meaning.** Every page gives all four a job. A second layer per page is 4 more things a page, none of them printed on the FM-1.
5. **It stores nothing.** A modifier reaches settings that already exist. All 32 knobs already have pages. There is no 33rd to reach without a new save format.
6. **The browser.** Shift-drag or a sticky SEL would be needed; a mouse can't hold a button and turn a knob.

## What it would be good for

Not for more sound knobs: they all have a page. The honest use is **reach**: something useful that is two page-presses away from where the hands are. The best
candidate is the pets' levels, which today mean leaving the page you are playing on.

## The proposal, if it is wanted

- **SEL held, and a knob turned: that knob is the level of Pancake, Zed, Mr. Pickles or G**, left to right, on any page. The screen shows the four levels as a strip
  while SEL is down, so it can be seen before anything is turned.
- **SEL acts on release.** Let go without touching anything within half a second: the page changes as now. Touch a knob: no page change.
- **Hold SEL for the moods goes away.** HOUSE RULES keeps the switch, where it already is. This is the established function that would move: it needs a yes.
- **The knob picks up where the level is**, as knobs do after a page change, so nothing jumps.
- **GLO with SEL still explains.** GLO wins, as it does everywhere.
- **Not in PAWS ON**, where the keys are the instrument and a held button is one more thing to let go of wrongly.
- **In the browser:** SEL becomes sticky for one gesture: click it, drag a knob, and it lets go by itself.

What it would need before it could ship: the state machine written out and tested key by key, on the FM-1's buttons and in the browser (press, release, hold,
knob during hold, GLO during hold, page change during hold, a key-up that never comes); the manual's table and the help cards changed; and the owner saying that losing
"hold SEL for moods" is fine.

## Why not now

It is a control-map change, and this sprint's other three parts each need listening already. A fourth thing to judge, with its own relearning, would blur what is
being asked. It is written down so that it can be a small sprint of its own.
