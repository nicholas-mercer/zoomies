# Sharing, backups and first-time testing

**Merged and out with 1.6.1-beta1** on 30 December 2026, on the owner's word. No result from the five-minute check had been reported by then. What follows was written before that.

Branch `feat/sharing-and-backups`, from `main` at `2a4a00c`, 30 December 2026. The website's own scripts, tests and words only. **`app/` and `base/` have no change:** the instrument, its sound, its saves and the released package are what they were.
Nothing here was tried on a real FM-1, a phone, Safari, Firefox or a screen reader, and no tester has seen the exercise.

**What describes what.** The installer offers 1.6.0-beta1 (tag at `223d024`). The browser version is whatever `main` is: the same music and sound, plus counters that only a measuring build uses. The docs described both rightly, but for the four things [below](#what-the-docs-had-wrong).

## What was wrong, and is mended

Each was made to happen on the old site first. The check that shows it is in `tests/play_test.mjs`.

| What happened | Now |
| --- | --- |
| The browser can't save. A creation goes into a box: "couldn't save it". **The same again, into the same box: "is in box 2".** It wasn't kept | Said each time. What the browser really holds is read back after every save |
| The browser can't save, and Switch off said **"Your boxes are still here"**. They were gone | It says the last changes are gone, and what was saved before is still there |
| Storage fills up while playing. A box packed on the panel was lost at the next reload, and nothing said so | The note that was there for private windows shows as soon as a save fails |
| **The instrument's own "MIDI ports" set to an FM-1, and then the page connected to one: the two answered each other without end.** In two simulators, one question made 200 messages each way in 0.8 s and didn't stop. No box changed | What the browser's Zoomies answers this page no longer goes out of that port. Notes, clock and other SysEx do. No permission changed |
| A link opened in the same tab while the page was busy, connecting for instance, was dropped without a word | Shown when that's done. What the page had said stays |
| After Factory reset the page still thought the instrument was on | It knows, and offers nothing of the old one |
| Sent to an FM-1, a creation from a link was still "ready" at the top of the page | Gone |
| "Save every box" didn't say whose boxes | "… and 4 boxes on your FM-1" |

And in the tests: earlier tabs were left open, so Chrome gave the page one timer a second and some waits ran out without saying so. Each tab is closed now, and a wait that runs out is a failure.

## What the docs had wrong

- **INSTALL said to press "Save every box" before updating, and not to choose the FM-1 first.** That saves the browser's boxes.
- "Save them first if you'd like to go back to the older version": **the page can't put files from 1.3.0-beta1 or older back,** into any version.
- "A link isn't stored anywhere": it's in the message, the app that carried it and the browser's history.
- How to put a backup back was one sentence. What a creation leaves out, and what a browser forgets, weren't written down in one place.

## What is covered

**S** the real code in the simulator, over its USB protocol. **C** a real Chrome, muted, with a made-up FM-1. **W** the browser's instrument, without a browser.

| Flow | Was covered | Added | Result | Still for a person |
| --- | --- | --- | --- | --- |
| Link: copy, open, look, choose | S, C: round trip, 13 bad links, copying refused, nothing changes until chosen | C: while busy; nothing left behind. W: given a creation before the first sound | One defect, mended | Chat apps, phones |
| One file, out and in | S: every kind of bad file, byte for byte back | C: the real file picker; a file name with markup in it is only words | Good | |
| Files with a good checksum and nonsense inside | 60,000 read | Once, not kept as a test: 10,307 made, 3,546 that were taken were played and boxed under a memory checker | No fault | |
| Every box, and back | Nothing opened the zip | C: the zip's contents against what was there, an unreadable one, an FM-1 that stops half way, each file back in its box | Good. No partial zip | A real FM-1 |
| Which instrument | C: changed boxes, unplugged, another one plugged in, two at once | C: Factory reset, the picked MIDI port | Two defects, mended | A real FM-1 and a DAW |
| USB: silence, lost answers, unplugged | S, C: before, during and after the last message; never sent twice by itself | | Good | Real cables |
| The browser keeping things | Storage refused: the note only | C: refused, full while playing, reload, off and on, room again | Three defects, mended | Safari, Firefox, private windows |

**What "it's in the box" means.** On an FM-1, that it answered after its flash write reported success. Whether it survives switching off on a real one, above all with the B36014 chip, is a hardware question that is still open. In the browser, that it was read back from storage.
"Is playing" promises nothing about keeping.

**Why no sound was measured.** No file that makes the instrument changed, so there's nothing to compare. The ordinary tests ran anyway.

## The four examples

`calm`, `warm`, `playful` and `wild` in `site/examples/` are made by `site/make_examples.py` from written recipes, in the simulator. They are format 5, engine 3, today's. `make_examples.py --check` makes them again from the current code and compares, in every site test, and it passes: they do represent the current engine.
They were last made on 30 December 2026 (`0e97bfa`, `8ff2910`, `fea9c93`). Nobody picked them by ear for 1.6 that we know of. That's a job of its own, and wasn't touched.

## Left as it is

- **fm1-base's page saves without looking whether it worked, and forwards the companion's answers to any MIDI port.** Both are handled from our side, in `site/js/emu-port.js`. Its author may want to know.
- A backup is read box by box, not in one instant. Pack something during it and either may be in the zip.
- A box that is damaged in an FM-1's flash is shown as empty, and so is missing from a backup without a word. Saying so needs a change in the firmware, so it's only written down here. *(Since then: [box integrity](../box-integrity/README.md).)*
- There's no putting back a whole zip at once, on purpose.

## For testers

[Ten minutes with Zoomies](../beta/TEN-MINUTES.md), with the FM-1 extra and what to write back. [From a report to a case](../beta/TRIAGE.md), for us. [The plan](../BETA-PLAN.md) links both. Nothing was sent or posted.

## Five minutes, before you merge

On the pull request's preview, in Chrome. Its boxes are its own: yours on the real site aren't touched.

1. Switch on, SEQ, SAVE, a white key. Load the page again: is the box there?
2. Copy a link, press ARP, paste the link in the same tab. Do you get to choose, and is it the same tune?
3. With your FM-1: "An FM-1 over USB", Connect, "Save every box". Does it say "on your FM-1"? Does the number of files fit your SAVE screen?
4. Open one of those files and put it in an **empty** box. Switch the FM-1 off and on. Still there?
5. Read [Back up your boxes](../MANUAL.md#back-up-your-boxes) and [the exercise](../beta/TEN-MINUTES.md). Would you send that to a friend?

Merging puts the website up, by itself. It doesn't touch the firmware or its release.
