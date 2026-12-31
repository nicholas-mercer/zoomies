# What other FM-1 firmwares do about it

Read on 31 December 2026, for this sprint. Documentation and source only: nothing was installed or run, no demo was watched, and no code, artwork, sound or key combination was taken.
"Not found" means we didn't find it in what we read, not that it isn't there. Source line numbers are those of that day.

**Not a top ten.** The firmware hub's `catalog.json` has an `installs` number, but it doesn't say how it is counted or whether repeats are taken out, and two of these aren't comparable there. So: ten projects worth reading, in no order.

| Project, version read | A key or button that does two things | Taking something back | What the screen says | What we learned |
| --- | --- | --- | --- | --- |
| [Sloop](https://github.com/isod89/sloop-fm1) 2.8.5, 4 Nov 2026 | Tap or hold; the limits were raised (a tap 450 to 1000 ms, a layer 140 to 350 ms) | EDIT and a key erases; one level of undo | NOTE DELETED, or NO NOTE; "AGAIN:" to confirm | Knobs are ignored for 250 ms after a layer closes. Punch-ins last only while held |
| [Jiant FM](https://github.com/juanjiant-bit/JIANT) 10.9.78 beta, 30 Dec 2026 | The same button again: the next page of its group | Undo switches one step to and fro | A trail at the bottom of where you are | It had a lock by double tap, and took it out |
| [Skiff](https://github.com/illuminus5/skiff) 2.8, 12 Dec 2026 | Tap goes round; holding HOME shows a map | Six steps | The first tap teaches its own hold | Took its double-tap lock out: quick taps set it off. Macros glide home, and the footer says so first |
| [Felucca](https://github.com/hugelton/Felucca) 1.8.6, 22 Dec 2026 | Layers, with a double-tap lock (300 ms) | Not found | Every layer names its way out. Hints are off at first | Let go: back. Another key keeps it |
| [Baud Girl](https://baudgirl.com/work/FM-1+VA/manual) FM-1+VA 103, 16 Dec 2026 | One rule for all navigation | Play the note again to remove it; undo not found | Marks for "more", "back" and "not now" | The same gesture adds and removes. Timing unknown: no source |
| [AMB-1](https://github.com/charlesvestal/fm1-amb) 1.3.3, 29 Nov 2026 | Holding any button 900 ms is help, and letting go then does nothing | The same key adds and removes; undo not found | Help for the thing you hold | Something plays as soon as it's on |
| [FMini-1](https://ruppert.github.io/fmini-1/manual/fm1/) 2.6.9, 28 Dec 2026 | Repeated taps; holds of 450 to 700 ms | Holding REC clears everything; undo not found | Asks before a save goes over another | A hold that empties everything is easy to do by accident |
| [Obervave](https://github.com/zvenson/obervave) 4.1, 31 Dec 2026 | Tap under 600 ms; HOME locks a layer | One step; it keeps one before clearing | Warns at 500 ms, clears at 1200 | Say it, then wait, then do it |
| [FM1 Open](https://github.com/m-vave/fm1_open) V14, 19 Oct 2026 | Hold 600 ms | HOME and SAVE | "2/8 STEP DETAILS"; CLEAR is a written menu | Clearing in words, with a scope |
| [Mutable Dreams](https://kidbee85-beep.github.io/mutable-dreams/) 2.5, 10 Dec 2026 | Hold for help, about 0.85 s | Confirming names the target; 12 s to back out | "HOLD: HELP" in the footer | 46 pages: help has to be where you are |

## What we took from it, best first

1. **Say what is going to happen before it does,** and let go to call it off. HOME, ARP and a full box do that now.
2. **One undo that names what it takes back.** HOME takes the last thing first, and says how much is left.
3. **Say where a button goes next, where you are.** Pages with a second page name it.
4. **Take out with the scope in the words:** "your last 2 notes", never "clear".
5. **No lock by double tap.** Two of these had one and took it out.

None of the ten was found to mark a player's notes apart from the ones the machine wrote. Most of them don't write any.

**Unknown:** how any of these reads on the device in a hand; whether beginners manage; what their videos show; Baud Girl's timings.
