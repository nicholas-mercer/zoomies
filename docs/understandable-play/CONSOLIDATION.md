# Making it clear: a second pass

Branch `feat/understandable-play-2`, from `main` at `669f745`. The app it is compared with is the released 1.7.0-beta1 (`ace3675`). Released as 1.7.1-beta1 on 31 December 2026, on the owner's word, before any FM-1 had run it. No new feature, page, setting, sound or rule for the tune. A box or link from either opens in the other.

**Nobody has tried this on an FM-1, and no beginner has tried it.** Everything marked as checked was checked in the simulator, or in a browser on a computer. The two exercises at the end are for finding out.

![1.7.0-beta1 above, this branch below, at the FM-1's own resolution, from the simulator](../img/understandable-play/consolidated-before-after.png)

*The same keys at the same moments. Left to right: caught while yarn still hangs; HOME held; just after; PAWS ON; two gestures held; HOUSE RULES.*

| Out, back in, and a hold let go too soon | PAWS ON both ways: black key 11, then FX twice |
| --- | --- |
| ![HOME](../img/understandable-play/consolidated-home.gif) | ![PAWS ON](../img/understandable-play/consolidated-paws.gif) |

*Simulator, ten pictures a second. Not a recording of an FM-1, or of somebody trying it.*

## What was wrong

Each was made to happen in 1.7.0-beta1 first.

| In 1.7.0-beta1 | What it was | Now |
| --- | --- | --- |
| Throw two notes, wait for his answer, press SEQ: "yours 2" becomes "yours 4", and his ears turn into your rings | **Wrong.** SEQ forgot which yarn was his. Nothing you heard changed | His stays his for as long as it hangs |
| "caught" beside "yours: 2, fading" | **True.** The tune is caught. Yarn thrown before SEQ isn't in it, and still fades | Kept. With both kinds, the corner counts each beside its own ring |
| Two throws into one step of a caught tune: one ring, "yours 2" | **Wrong count** | The rings are counted |
| In UNDER THE SOFA, where G has the tune, your lasting notes have no ring | **Missing** | A ring on G's note |
| Other gear's Start (MIDI) while notes of yours are in a caught tune: the rings go and HOME can't take the notes out, but they still play | **Way back lost** | Still marked, still come out |
| Loose yarn sounds, and its ring looks the same as before | **Missing** | Solid white while it sounds |
| HOME let go after "KEEP HOLDING" had appeared: off to MISCHIEF | **Changing your mind did something** | CANCELLED, and you stay where you are |
| After taking notes out, the way back was said for under two seconds and worked for ten | **Hidden** | Said for as long as it works |
| "undoes the new tune", when knobs you turned since go back too | **Not the whole story** | "back to before the new tune" |
| PAWS ON: no way to tell which keys. The page's name goes when a key is held. "let go" is said about two different keys | **Unclear** | Key numbers; the name stays; "release black 11" or "HOME: exit" in the corner, "Release to return" for white keys |
| A bar over each four keys that moves by itself | **One thing too many** | Gone. A held key is white, lower, and under a mark |
| START: ASLEEP / PLAYING, MOODS: IN | **START reads like the PLAY button.** It is how they are after you switch on | POWER ON. MOODS: YES or NO. NOTES IN: NONE, JACK or BOTH |

## What each mark means

| Mark | What it is | Goes away? | Sounds again? | Is the tune changed? | Out |
| --- | --- | --- | --- | --- | --- |
| Hollow white ring | Your loose yarn | Yes, smaller each time round | Until then | No | Hold HOME: all of it, and his answer |
| Small ring with ears | Pancake's answer | Yes, sooner | Until then | No | With yours, or alone if yours is gone |
| White ring round a dot | Yours, in a caught tune | No | Every time round | Yes | Hold HOME: the last few you threw, then the ones before |
| Dot without a ring | Theirs, or a tune they learned from you | As the tune wanders; not while caught | Yes | It is the tune | Learned: hold HOME, "back to before the learned tune" |
| Solid white | Sounding now | | | | |

A note from a keyboard in the MIDI jack or over USB counts as yours while the tune isn't caught. Into a caught tune it sounds once and changes nothing. A box keeps the notes but not whose they were: opened again, they are the tune's.

## What HOME does

| You | What happens |
| --- | --- |
| Tap (under a quarter of a second) | The room. From the room: MISCHIEF |
| Hold | From a quarter of a second it says what it will do, and a line fills up |
| Let go before the line is full (0.55 s) | CANCELLED. Nothing changed |
| Hold until it is full | The first of these that is so |
| It changes while you hold (a note fades, the ten seconds run out) | NOTHING DONE. Since 1.7.2-beta1 |

1. **A big change was the last thing you did** (new tune, sound, vibe, opened or packed box, learned tune): back to before it, knobs too. Again: all of it back. If you undid it more than ten seconds ago and there are notes of yours, those go first.
2. **Your last throw went into a caught tune:** that handful out.
3. **Yarn in the air:** all of it out.
4. **Older handfuls in the tune:** the last one out.
5. **You took notes out in the last ten seconds, and none are left:** the last ones back. Knobs stay where they are.
6. **An older big change:** back to before it.
7. **Nothing:** it says so.

Only 1, 6 and 7 go on to a clean slate if you keep holding. A hold that takes notes out or puts them back never does.

**What this gives up**

- A slow tap on HOME (a quarter to half a second) in the room no longer opens MISCHIEF. It says CANCELLED, and to tap. A hold that shows what it will do has to be safe to let go of.
- Undo is still one step. After ARP and then a knob, undo takes the knob back too. Saying so was the small fix; knobs with their own undo would be another history.
- A new tune, sound or vibe lets go of loose yarn, as it always has. Undoing it doesn't bring that back. Notes in a caught tune do come back.
- Take out two handfuls, and only the last one can be put back.

## PAWS ON

| In | Out | The corner says |
| --- | --- | --- |
| Hold black key 11 | Let go of it | release black 11 |
| FX, FX | HOME, or any page's button | HOME: exit |

White keys 1-4 WOBBLE, 5-8 SHINE, 9-12 BLOOM, 13-16 PUMP. How full a key is drawn is how far it goes. Of two in one group, the one further right counts. Which key does what is as it was in 1.7.0-beta1.

## What was checked

- `sh tests/run_tests.sh` and `sh tests/run_site.sh`: passed. New: [recovery.txt](../../app/tests/recovery.txt) plays the HOME table by its keys, and asks what is in the tune and in the air, not only what the screen says. `paws.txt` has four gestures at once, let go in another order, one pressed again, and a knob between. `music_test` has his answer staying his, in every seed it plays.
- `python3 tools/lab/steady.py v1.7.0-beta1 now`: 28 scripts at two held loads. **27 sound the same to the last sample and send the same MIDI.** `recovery` differs from second 65 on: that is where other gear's Start comes, and HOME can now take the notes out. (It says "NOT the same" because of that one, and because the wording some scripts ask for has changed.)
- `app/sound/` isn't touched, so what gestures cost is what they cost in 1.7.0-beta1. That is measured on a computer. **It says nothing about an FM-1's load.**
- In a browser, by keyboard: PAWS ON held open with FX, a white key held, and the window losing focus lets the key go and leaves the page open.
- Words against the ground, and a key's filling against the key, in eight of the nine vibes (not TOY BOX): 10 to 1 or more, and 3.8 to 1 or more.
- No screen reader has been tried with the new words.

## Five minutes on an FM-1

*(Since then: [one list, with a guide that writes the results down](../acceptance/README.md). Use that one.)*

With 1.7.1-beta1 on it. Write down what you see, also where it is fine.

1. **Reading (1 min).** At arm's length: FX, FX. Can you read the key numbers and the corner? Turn to 3 AM and RUST CLAWS and look again.
2. **Keys (1 min).** Press white keys 1, 4, 5, 8, 9, 12, 13, 16, one by one. Does the same key turn white on the screen? HOME. Then hold black key 11, press one, let go of black key 11 first. Are you back where you were, and does the sound come home?
3. **HOME (1 min).** SEQ, throw two notes, wait for the rings. Hold HOME until KEEP HOLDING, let go: CANCELLED, both still there? Hold until REMOVED. Hold again: NOTES RESTORED? Does tapping HOME for MISCHIEF ever say CANCELLED by accident?
4. **All at once (1 min).** 3 AM, ZOOMIES (ALGORITHM) far right. FX, FX. Hold one key in each group, let go in another order. Any click, gap or note that hangs?
5. **A knob meanwhile (1 min).** Hold white key 8, turn KNOB 1, let go. Is the sound where the knob is now? Then hold two gestures for twenty seconds: does the music stay in time? If you use the Workbench, note the load it shows before and during.

## Ten minutes with somebody new

> **Use [Watching somebody play](../beta/WATCHING.md) now.** This one was never done, and is kept as it was written.

One person who hasn't used Zoomies. Say only: *"This plays by itself. White keys add to it. Do what I ask, and say what you're thinking."* Don't point. If they're stuck for a minute, say "the screen may help", and write that down.

| Ask | What should happen | Seconds before the first press | What they did instead, and what they said |
| --- | --- | --- | --- |
| "Add a few notes of your own. Which ones are yours?" | White keys. They point at the rings | | |
| "Will those stay?" | They say no, from the screen | | |
| "Take them out again." | They hold HOME past the line | | |
| "Make it so they're asleep when you switch it on." | SEL three times, KNOB 3 | | |
| "Hold the last black key. Bend the sound, then make it normal again." | White keys, let go | | |
| "Get out of here." | They let go of black key 11 | | |
| "Now do that with one hand, and get out." | FX, FX. HOME | | |
| "Keep this one." | SAVE, a white key | | |

Afterwards: "What does the ring mean?" "What does HOME do?" Write down their words, not better ones. Three people are enough to see where it goes wrong, and too few to say that it doesn't.

## Left alone

Both wait for what the exercises show, and neither is started: whether a quarter of a second is the right length for a tap on real buttons, and whether "release black 11" is understood by somebody who hasn't counted the black keys.
