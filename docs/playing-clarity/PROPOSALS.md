# Three proposals

**These are recommendations for review, not owner-approved behavior changes.** Nothing here is built. Each can be taken, changed or turned down by itself. The first is part of step 3 in [the roadmap](../ROADMAP.md); the other two wait outside it.

## 1. Undo what SEQ did

**Today.** A tap of SEQ catches or lets go, and undo doesn't know. Hold HOME after ARP and then SEQ, and it is the ARP that goes. Only SEQ held on, to go back in time, can be undone.

**Proposed.** Each press of SEQ is one step for undo, whichever of the three it was: catching, letting go, or going back.

| What you did | What HOME, held, brings back |
| --- | --- |
| Caught it | The tune loose again, with its notes as they were when you pressed |
| Let it go | The same loop, caught again, note for note, however far the boys have taken it since |
| Went back in time | What was playing before that press, caught or loose. One hold is one step, however far back it went |

- **Comes back:** the notes, their lengths and tangles, and whether they are caught.
- **Stays as it is:** the sound knobs, vibe, tempo, key, loudness, who is in bed, and the boxes. Going back in time is undone with its knobs today, so that would change too.
- **Still one step.** Undo again redoes it. Held on, HOME first puts back what undo took, then makes the clean slate from there, as now.
- **What it costs:** after ARP and then SEQ, the tune from before ARP is out of reach. That is the choice to make here.

**It works if**

1. Catch, wait four bars, HOME: loose, with the notes from the press. HOME again: caught, the same loop.
2. Let go with TANGLE at 80, wait eight bars, HOME: the loop is the caught one, note for note.
3. Catch, turn BRIGHT, HOME: loose, and BRIGHT stays where you turned it.
4. Hold SEQ back three rounds, HOME once: what played before the press.
5. ARP, SEQ, HOME: the new tune, loose. The old one doesn't come back.
6. Catch, then hold HOME to the clean slate, then HOME: the caught loop is back.
7. Catch, add yarn, HOME: only the yarn goes.

## 2. TANGLE for everybody that keeps them different

**Today.** Everybody gets the tune's new value. With the tune at 20 and G at 60, one click up makes all four 22.

**Two simple ways that don't work well**

- **Setting them all alike** is easy to explain, and it's a quick way to calm everyone. It throws away what you set for each.
- **Adding the same to each** keeps the distance until one reaches 0 or 100. Then it's squashed, and turning back doesn't undo that.

**Proposed: a master over what each has of its own.** Each pet keeps its own value. The master starts at the average of the four and moves them all together:

- Turned down, each goes toward 0 in proportion. At 0 all four are at 0.
- Turned up, each goes toward 100 in proportion to the room it has left. At 100 all four are at 100.
- Every value is worked out from the pets' own, never from the last result, so going there and back lands exactly where it began.

With 20, 60, 40 and 40 the master shows 40. At 20 they are 10, 30, 20 and 20. At 70 they are 60, 80, 70 and 70.

| | |
| --- | --- |
| **Zero** | Everybody still, as today |
| **Back from zero** | Their own values are remembered, so the differences return |
| **One pet's key held** | Sets that pet to what you see. All four as they are now become their own, and the master starts again from the average |
| **That, with the master at 0** | Only that pet moves. The others stay at 0, and what was remembered is dropped |
| **SEQ** | Keeps the four values as they are. The master doesn't move them while the tune is caught, as TANGLE does nothing you can hear there now |
| **Boxes, saves, power off** | The four values as they are, in today's format. The remembered ones aren't saved: at 0 when the power goes, they come back equal |

**To decide:** is losing the differences after a power cut at 0 acceptable? Keeping them needs room in the save format. And do you miss "make them all alike"? A pet's key can still do it, one by one.

**It works if**

1. 20, 60, 40, 40: master to 0 and back to 40 gives 20, 60, 40, 40.
2. The same by way of 100, and after fifty turns up and down.
3. Whoever had more never has less than another on the way. They can only be equal at the ends, or by rounding.
4. Master down to 20, then G set to 50: G is at 50 and the others don't move.
5. Pack it with the master at 20, open it: 10, 30, 20, 20, and the master shows 20.
6. All four at 0 from a box: turned up, they rise together.

## 3. Say when notes are turned away

**Today.** SPACE always shows whose notes count. A keyboard on USB that isn't let in plays nothing, and nothing says so at that moment.

**Proposed.** One line, once: **NOTES FROM USB**, "not let in. Hold FX to change that". With notes switched off altogether it names the jack too.

**It is only about notes the setting turned away.** A note counts if it is a real note-on, louder than 0, not on the drum channel, and it came in where the setting says no. These never count:

- clock, start and stop, note-offs, wheels, pedals and programs
- our own notes coming back within 0.3 s. Today the setting is looked at before that, so the order has to change, or a computer that echoes us would set it off
- notes dropped because somebody else is playing, or because there were too many at once. Those were let in

An echo that comes back later than 0.3 s can't be told from a player. The line may then be wrong, which is one more reason to show it rarely.

**How rarely.** Never on top of another message, never in the lights. Once, then not again until a minute has passed with nothing turned away, and at most once in five minutes. Changing the setting starts that afresh.

**What it needs.** The audio side has to count: one number, written there and read by the screen, with no waiting on either side. That is new work in the audio interrupt, so it needs its own reading on an FM-1.

**It works if**

1. Set to the jack only, one note from USB: one line. A hundred more in ten seconds: nothing more.
2. An hour of MIDI clock on USB: nothing.
3. A computer that sends our notes straight back: nothing.
4. Notes let in, two keyboards at once, or a chord of twelve: nothing, though some are dropped.
5. Drums on channel 10, or only note-offs: nothing.
6. While UNDONE is on the screen: the line waits or is left out.
7. A screen reader says it once.
