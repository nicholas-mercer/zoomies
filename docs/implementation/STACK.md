# The stack

**All nine were merged on 30 December 2026,** in two goes: 10 to 13, then 14 to 18. GitHub sees them as one stack and rebased the second half after the first, so the commits named in 14 to 18 have new numbers and the same files.
They went out together as [v1.2.4-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.2.4-beta1) the same day. What is left is the measuring. The rest is how it was done.

What is built, in the order to merge it. The why is in [PLAN.md](PLAN.md). **Read the copy on the last branch of the stack**: each candidate adds its own part.

It was built on `main` at `72fdbaf`, when `v1.1.0-beta1` was the latest release. The research is [pull request 9](https://github.com/nicholas-mercer/zoomies/pull/9): separate,
and it can go in before, after or never.

## Before you merge anything

**A merge to `main` publishes the website, and with it the browser version of whatever engine is on `main`.** So a merge is a release for everybody who plays in a browser. The FM-1 changes only when you tag.
Vercel's preview on each pull request is the same thing, privately: play it there first.

## How to merge

GitHub links pull requests like these into a stack. Merging one from its page merges every open one below it too, if none is a draft, and then rebases the ones above. What follows is for one at a time.

Use **Create a merge commit**, as for pull requests 1 to 8. It keeps the commits, so the next pull request stays clean.

For each, from the top of the table:

1. Read it, play its preview, do its checks. "Ready for review", then merge.
2. Open the next one. If GitHub hasn't changed its base to `main` by itself, do: Edit, next to the title, base `main`. (Or `gh pr edit NUMBER --base main`.)
3. "Files changed" should show only that candidate. Wait for "Test and build" to be green against the new base. Then it's that one's turn.

Don't delete a branch until the pull request after it points at `main`: GitHub may close it.

**If you squash** instead, the next branch still has the old commits, and would show them again. Then, for the next branch (here `NEXT`, whose parent was `PARENT`):

```bash
git status --short
```

Nothing may be listed. Then:

```bash
git fetch origin && git switch NEXT && git branch backup/NEXT && git rebase --onto origin/main origin/PARENT NEXT
```

```bash
./tests/run_tests.sh && ./tests/run_site.sh && git push --force-with-lease origin NEXT
```

The branch after that then starts from the new `NEXT`: the same three steps, with `backup/NEXT` in the place of `origin/PARENT`. Never force-push `main`.

## Candidates

| | Version | Branch | Pull request | Builds on |
| --- | --- | --- | --- | --- |
| 1 | 1.1.1-beta1 | `stack/01-measure` | [10](https://github.com/nicholas-mercer/zoomies/pull/10) | `main` |
| 2 | 1.1.2-beta1, website only | `stack/02-link` | [11](https://github.com/nicholas-mercer/zoomies/pull/11) | 1 |
| 3 | 1.1.3-beta1 | `stack/03-answer` | [12](https://github.com/nicholas-mercer/zoomies/pull/12) | 2 |
| 4 | 1.1.4-beta1 | `stack/04-catch-back` | [13](https://github.com/nicholas-mercer/zoomies/pull/13) | 3 |
| 5 | 1.2.0-beta1 | `stack/05-theme` | [14](https://github.com/nicholas-mercer/zoomies/pull/14) | 4 |
| 6 | 1.2.1-beta1 | `stack/06-bass` | [15](https://github.com/nicholas-mercer/zoomies/pull/15) | 5 |
| 7 | 1.2.2-beta1 | `stack/07-breath` | [16](https://github.com/nicholas-mercer/zoomies/pull/16) | 6 |
| 8 | 1.2.3-beta1 | `stack/08-chords` | [17](https://github.com/nicholas-mercer/zoomies/pull/17) | 7 |
| 9 | 1.2.4-beta1 | `stack/09-night` | [18](https://github.com/nicholas-mercer/zoomies/pull/18) | 8 |
| — | none | none | none | Waits for [the measuring](FM1-MEASURING.md) |

Each pull request has the commits it was tested at. The number is a proposal until somebody tags it.

### 1. Measurement

- **Changes for a player:** nothing. The ordinary build's code is the same.
- **Checked:** `./tests/run_tests.sh`. The compiler's output for the sound and the music is identical to `main`'s, on this Mac.
- **Left for you:** [an evening of measuring](FM1-MEASURING.md), about 50 minutes. Only item 10 waits for it.

### 2. Copy a link

- **Changes for a player:** the Play page only. The firmware's code is candidate 1's.
- **Checked:** `./tests/run_site.sh`: twelve links of v1.1.0-beta1's creations open byte for byte, and are kept for good in `tests/fixtures/v1/links.txt`. Links cut, changed, foreign, too long or from a later
  version are refused. By hand in one desktop browser, at computer and phone width: open a link, play it, copy it, a broken link, and a browser that won't copy.
- **Left for you:** a real phone (iPhone and Android), opening a link from inside the chat apps your friends use, a screen reader, and copying from an FM-1's box over a real cable.
- **Merging it publishes it.** Links go on the site's own address, so any made on a preview point at the preview.

### 3. Pancake answers

- **Changes for a player:** throw two or more notes, pause for half a bar, and he throws them back: same rhythm, a step further the way you were going, ending on home. One answer hangs in the loop at a time.
- **Old creations:** play as they did until you throw yarn into them. Caught ones get no answers. The file format is the same, and an answer is saved as ordinary yarn, so 1.1.0-beta1 opens it.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. 500 made-up phrases: every one of up to four notes is answered, in time, over nothing of yours. The 64 baseline tapes are unchanged.
- **Assumed:** half a bar is the right pause; Pancake alone, not Zed or G.
- **Left for you:** play it at the slowest and fastest vibes with ALGORITHM at 20, 50 and 90. Is he answering too often? Too late? Nobody has listened to it.

### 4. Catch what just happened

- **Changes for a player:** hold SEQ to catch the last time round, as it was heard, not as the boys have left it since. Keep holding: up to four back. A press works as before.
- **How:** the engine writes each stitch down as it plays it. The app keeps the last four whole times round (about 700 bytes) and turns the chosen one into an ordinary caught loop. The file format is the same.
- **Not in the history:** the time round with the drop in it, a caught loop, and anything from before a new tune, an opened box, a changed vibe or an undo.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. 2,280 times round compared, event for event, with what they sound like when caught afterwards: the same, except the tail of one stutter in about 1 of 75 (it
  changed halfway, and a stitch can't be two things). A simulator script holds SEQ, goes back, undoes, and runs out.
- **Not the same as you heard it:** toys you were holding, yarn still bouncing in the air, and the knobs, which stay where they are now. Undo restarts the part of the song you were in.
- **Left for you:** on the FM-1, is just over half a second right before it goes back, and 0.9 seconds between steps? Can you tell which one you want in that time?

### 5. The contract, and a tune that goes somewhere

- **Changes for a player:** in new tunes (ARP), two parts of the song develop the tune. Zoomies: it ends on the fifth, then answers at home. Just the cats: its opening a step along, two steps along, then all of it.
- **The contract:** [COMPATIBILITY.md](COMPATIBILITY.md). Read that first. It is why 5 to 9 can be merged one at a time.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. The 64 baseline tapes are unchanged. 200 tunes with and without it: the same everywhere but in those two parts, never more than 8 of the loop's 32 steps differ, and
  the boys, Zed and the engine's luck do the same in both. Damaged, foreign and later files are refused with nothing touched.
- **Tests changed, and why:** `save_test.c` said "a later version" with a 2, which is now a real one: it says 3, and a way nobody knows is tried too. No expected sound was changed.
- **Assumed:** every other time round in zoomies isn't too often, and a step or two along is the right distance.
- **Left for you:** press ARP a few times in each vibe and let the song run for three minutes. Do you notice? Does it sound meant?
- **After merging it,** tunes from the browser version won't open on an FM-1 with 1.1.x. It says so. Release soon after merging, or hold the merge until you're ready to.

### 6. G leads

- **Changes for a player:** in new tunes, the last eighth before the chord moves is a note on the way there. Only where he plays short notes: five vibes of eight.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. 300 tunes with and without it: nothing but that one bass note differs. It is always in the mood, within four semitones of where he goes, and never a semitone or a tritone
  from the tune there. He leads into 98 of 100 chords; for the others nothing fitted, so he plays what he always did.
- **Not looked at:** Zed's sparkles, two octaves or more above. They can be a semitone away.
- **Left for you:** BIG ROOM and SUNBEAM, three minutes each, on something with a real bass. Every chord may be too often; every other would be a small change, but only before this is merged.

### 7. Phrases that breathe

- **Changes for a player:** a new tune rests at the end of its two bars: a beat in the driving vibes and the slow ones, up to a beat and a half in the others.
- **How:** when the tune is knitted, stitches from the last beat change places with quieter ones earlier on. None is added or taken away, so ZOOMIES gives the same number of notes at every setting, and fills the gap as it goes up.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. 4,000 tunes, at all 101 settings of ZOOMIES: exactly as many notes as without it. At 40 the rest at the end went from 1.1 sixteenths to 4.4 (drive), 5.0 to 5.8 (slow), 1.4 to
  5.3 (jagged) and 4.0 to 6.4 (gentle), and every tune has one. In 2,000 tunes there are now 249 rhythms for drive, not 36.
- **Watch out for:** what makes room goes somewhere else in the bar, so the strict threes of BIG ROOM and LASER POINTER are now a little less strict.
- **Left for you:** exactly that. Does BIG ROOM still push? Ten taps of ARP in each of BIG ROOM, 3 AM and LASER POINTER.

### 8. Smoother chords, and one that leaves

- **Changes for a player:** in new tunes the pad's three notes move to the nearest ones, and the third chord of four is another every other time round. The first is always home.
- **How:** which third chord it is follows from the count of times round, which a caught loop holds. So a caught loop has the same four every time, and catching backwards (SEQ held) gets the one you heard.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. All five moods in all twelve keys: three different notes in every chord, the root among them, all in the mood or the root. Each voice moves 1.2 semitones a change, where it was 3.6.
  RAINY WINDOW gains least (2.7): its way back to the first chord is still a jump.
- **Assumed:** the five other chords (`OTHER` in `music.c`). They are the usual relatives, chosen from the notes, not by ear.
- **Left for you:** one vibe of each mood, for two rounds of the chords with the pad up. Any chord you don't like is one number to change, but only before this is merged.

### 9. A night with an ending

- **Changes for a player:** in new tunes the song is 48 bars, not 44 and then 40 over and over. Settling down is twice as long. The last note is home, one bar is only the pad, and they wake up again with the tune as it first was.
- **Clocks and Catch:** it counts the same bars as before, so a clock that leads isn't touched. A catch holds the part you're in, and letting go carries on from there. Caught in the last bar, you get the tune and not the rest.
- **Checked:** `./tests/run_tests.sh` and `./tests/run_site.sh`. 100 songs, four nights each: 48 bars every time, each starting on the first chord, one note in the last bar. With Zed up the tune is back as it was on all 200 mornings; with her in
  bed it isn't.
- **Watch out for:** with Mr. Pickles in bed too, the last bar is silent but for echoes.
- **Left for you:** one whole night, about a minute and a half at 126 BPM. Does it end, or does it sound as if something broke?

### 10. Put It Back, the effect: not built

Nobody knows yet how much of a block an FM-1 has left. [An evening of measuring](FM1-MEASURING.md) says so, with the builds from candidate 1's pull request. No branch, no version, and nothing in any build, until then. If the longest
block in the worst case leaves a clear margin, the next step is an effect behind a compile-time switch like `ZOOMIES_MEASURE`, measured the same way before anybody gets it.

## Your checks, in an order that saves flashing

**Without an FM-1.** Every pull request has a preview in its checks (Vercel). Go down the table: play the preview, do its "Left for you", merge or stop. For 5 to 9 press ARP first: only new tunes have the new ways.

**One evening, two installs: the measuring.** With the measuring builds of candidate 1's pull request: [FM1-MEASURING.md](FM1-MEASURING.md). Any time. Only the effect waits for it.

**One install: the last candidate you mean to release.** Not one each: every build has all those before it. Take `zoomies-fm1-test-build` from "Test and build" on that pull request, write down its commit and SHA-256, save every box first. Then:

1. It starts, your boxes are there, and they sound as they did.
2. Throw three notes and stop: he answers (3). Hold SEQ through a song: it goes back (4).
3. ARP, then a whole night in RUST CLAWS and in LASER POINTER with ALGORITHM up. No clicks, no late notes (5 to 9).
4. Follow a clock from outside through the end of a night.
5. Pack a new tune, switch off and on: it's there. Copy a link from its box on the Play page, over the cable (2, 5).
6. Back to v1.1.0-beta1: it says "A LATER ZOOMIES" and leaves the boxes alone. Forward again: they're all there (5). **Save every box to your computer before this one.**

If something is wrong, the build of the pull request in the middle tells you which half it's in.

## Releasing, later, by you

These nine are out, as v1.2.4-beta1. The next time a candidate is merged and its checks are done, tag it as [PUBLISHING.md](../PUBLISHING.md) says. A tag starts the release workflow, which ends in a draft only you can see. After you publish it, put its
version and checksum in `site/site.toml`. The site's examples have the ways of 1.2.4-beta1: when a release with newer ones is the one people install, change `WAYS` in `site/make_examples.py` and make them again.

You don't have to release each one. Two good places to stop: after 4 (nothing new in the saved format), and after 9.

## If somebody carries on from here

1. `git fetch && git switch` to the last branch in the table, then `git submodule update --init --recursive`.
2. `./tests/run_tests.sh` and `./tests/run_site.sh`: both should pass before anything is changed. They share a build folder, so one after the other, or in two worktrees.
3. The next candidate is a new branch from there. `tests/fixtures/v1/events.txt` is never edited to make a test pass.
