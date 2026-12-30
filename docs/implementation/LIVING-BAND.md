# The living band

> **History.** This branch replaces the living band. What follows is how it was, to 1.3.0-beta1. Now: [the design](../design-by-playing/DESIGN.md).

The second engine, for new tunes. Out since 1.3.0-beta1. What each vibe is, and how it's made: [the vibes](VIBES.md). **Nobody has heard it on an FM-1.** [How to](DEVICE-AUDITION.md). Three builds have been heard, on a computer: the second (`d8de7c0`) was found much better and more distinct, the third (`44c47f9`, four worlds with a clearer direction each) better again, with more to change. The numbers below say what it does, not that it's
good. The old engine is still there, note for note, for everything already made.

## Why the loop settles

What 1.2.4-beta1 plays (`play_step()`, `knit()`, `tidy()` in `app/music/music.c`), and what each thing costs the ear:

| In the code | What you hear |
| --- | --- |
| One two-bar `hook` for the life of a tune; its second bar is mostly its first (`knit()`) | One idea. After a minute there's nothing more to learn about it |
| `home[]` never changes, and `tidy()` puts notes back every step. `WAY_NIGHT` copies home back each dawn | Notes stray, about 2 steps of 32, and are fetched. After 40 bars and after 640 it's just as far from home: movement, never a direction |
| `ROOTS`: four chords a mood, two bars each, always | The same harmony at the same pace. 3 different eight-bar sequences in 256 bars |
| `PART[7]`: the same parts, in the same order, at the same length | The form is a playlist. The third time round you know it |
| Bass figures are one a vibe; `on_the_way()` leads into nearly every chord | G has a pattern, not a part |
| `answer()` makes yarn, which fades in four rounds and never reaches the hook | It answers you, and then it's as if you hadn't been there |

Asked one by one:

- **Between seeds:** the tune's notes differ, but its rhythm, chords, bass and form come from the vibe. In the first eight bars two seeds share 47% of their rhythm.
- **Over seconds, minutes, an hour:** seconds, yes (stray notes, ghosts). Minutes: parts come and go around the same two bars. An hour: nothing that wasn't there in the second minute.
- **Between the players:** chords and bass agree because both read the same table. Zed's sparkles are a hash and don't listen. Nobody waits for anybody.
- **You, and who's asleep:** yarn is heard at once, never remembered. Zed in bed lets the notes stray further (11.6 steps after 40 bars), without a purpose. The others don't take over.
- **Only looks like change:** muting, density (`lift`), octave, effects, the drop. Most of what the song does is one of these.

**The three that matter most:** a memory of only two bars, a home that can't move, and four players without a common plan.

The report that should have shown this had three faults, now corrected: [SHAPE.md](SHAPE.md).

## What others do, and what was taken from it

Read as search results and summaries, not whole papers. Ideas only: no code, sounds or patterns of theirs are here.

| Approach | What it solves | How it fails | Small enough for Zoomies? |
| --- | --- | --- | --- |
| Loops that may forget: Mutable Instruments [Marbles' déjà vu](https://pichenette.readthedocs.io/en/latest/modules/marbles/manual/); Moog Labyrinth ([Sound on Sound](https://www.soundonsound.com/reviews/moog-labyrinth), [Perfect Circuit](https://www.perfectcircuit.com/signal/moog-labyrinth-review)) | One control from random to locked, and discovery within bounds | No phrases, no plan: what is lost is lost, and nothing returns on purpose | Yes. It's close to what the loop does already |
| Recombining what was played: factor oracles ([Assayag and Dubnov](https://dx.doi.org/10.1007/s00500-004-0385-4)) | Continues in the style of what it heard | Memory grows, and it has no intention | Not in this memory |
| Evolving with a judge: [GenJam](https://genjam.org/wp-content/uploads/2019/07/bilesicmc95.pdf), [a survey](https://arxiv.org/pdf/1402.0585) | Finds good ones, if somebody listens | The listening is the bottleneck. A formula in its place finds what the formula likes | Only to turn away the poor ones |
| Rhythm that makes you move: [Witek and others](https://www.ncbi.nlm.nih.gov/pmc/articles/PMC3989225/) | Some syncopation beats none and beats a lot | One study, drum breaks | Yes: some notes off the beat, never all |
| Chords that move little: [Tymoczko](https://www.princeton.edu/news/2006/07/06/composer-reveals-musical-chords-hidden-geometry) | Any chords can follow each other smoothly | Says nothing of where to go | Yes: six ways to lay three notes, the nearest wins |

**Two directions were compared.** (A) Better chance: the loop with a déjà vu, more tables, more ways. Cheap, and every fault above except the tables stays. (B) A plan: short tunes with an identity, told in
different ways, in phrases, in chapters. **B**, because what's missing is memory and intention, and no amount of chance adds those.

## How it works

`app/music/band.h` has the types, `band.c` the thinking, `music.c` the playing.

```
seed ─ mind (96 bytes: all it remembers) ─ plan (8 bars: who has which tune, over which chords) ─ page (2 bars, step by step) ─ notes
         └─ next mind = this one + seed + number of the phrase + what the player has set
```

| Over | What changes | What stays |
| --- | --- | --- |
| A step | LEAP, TRIP, ghosts when it's lively | The notes that carry the tune are never tripped over |
| A phrase, 8 bars | One of six things: how the tune is told, the chords, G, Zed, Mr. Pickles, how high. Two when the part changes | The other four or five |
| A part, 1 to 3 phrases | Who rests, how lively. Chosen by an arc, not a list | Hardly ever the same part twice in a row |
| A chapter, 3 to 6 parts | Whose tune it is: home, its partner, a new one (half of them a child of one you know), yours | The home tune comes back, likelier the longer it's away, with its own chords and height |
| Hours | Home itself may take up a note that was played another way, three at most, and then Zed puts it back as it was at first | The seed always knows the original |

- **A tune** is 3 to 8 notes with a place, a length, a weight and a height. Twelve ways to tell it in eight bars: plainly, as question and answer, left hanging, climbing, stretched, bare bones, mirrored,
  three beats against four, waiting, late, drummed, partner first. A chapter begins plainly, and after four phrases of play it's told plainly again.
- **Against boredom:** each of the six things has an age. What has gone on longest is likeliest to change (age squared), what has just changed hardly can. So nothing stays for ever and there's
  always something to hold on to. It needs no input and nothing unlocked. Under ZOOMIES 10, and in slow vibes, it changes about half as often.
- **Harmony:** seven notes, of which the mood's five are the tune's. Chords by what they do (home, its shadow, two ways out, two that lean back), chosen for each mood: SPOOKY leans from a semitone above, not
  from a dominant. A tune has its own four, one set for away, and each chapter may have another. Bass, chords, tune and Zed all read this one plan. A note on a beat, or held, may not rub against it.
- **Luck** is a hash of the seed, what is being chosen, and where. There's no running generator: the screen, a key or a copy can't use any up.

### Who does what, and when they sleep

| | Up | In bed |
| --- | --- | --- |
| **Pancake** | Tells the tune, plays with it, answers you. What you throw (three notes or more) is a tune of theirs from the next phrase, for good | No tune, and you hear what was under it. Zed never hushes, and leaves you at least a note every two bars |
| **Zed** | Listens for gaps: bell, echo, lace, a slow line against, along with him, or silence. In some vibes a clock, a run into the next bar, or drips. Phrases end at home, the home tune comes back sooner | The band strays further (20 more of 100), half the endings stay open, the home tune stays away longer |
| **G** | Six ways: plain, talking in the gaps, with the tune, holding one note, walking there, hardly at all. Which of them, and how long the notes are, is up to the vibe. A step towards the next chord only sometimes, and never against the tune | Mr. Pickles' lowest note says where the chord stands |
| **Mr. Pickles** | Chords to the nearest notes: plain, a seventh, open, or letting go now and then. Comes through at the end of some breathers | No chords. The tune's strong notes and G's say what they are |

An arrangement can give somebody a phrase off. It never leaves one alone, and never wakes anybody you put to bed. Mr. Pickles' run wakes the ones who only had a rest.

### The controls

ALGORITHM is how many notes. TANGLE is how far from home. LEAP and TRIP are luck, LEASH is steps before the page starts over: as before. **How fast it develops has no knob:** it follows the vibe and very low ZOOMIES.
The last three only touch Pancake's part: a tune of G's goes on over them.
To keep a moment, SEQ: the whole eight bars, everybody's part. Held: the phrase before, up to four.

### Work and memory

Nothing in it searches or waits. The most: eight tries at a tune and eight more to see whether home has strayed, at a new chapter. The next phrase is thought out ahead in three pieces, on steps 17, 19 and 21 of its last two bars.

| | Now | How known |
| --- | --- | --- |
| Heaviest tick, against a block of sound | 1.2% to 1.7%, was 0.3% to 0.4% | Timed on a Mac (`tools/listen/cost.c`). **Not an FM-1**, whose flash and cache are another matter |
| Opening a creation, in the interrupt | 1.5% of a block | The same |
| `music_t` | 1,936 bytes, was 781. There are four, so about 4.6 KB more | Counted |
| The FM-1's load, before 1.1.0-beta1 | 51% to 75%, both cores | Seen on Nicholas's with test build `ca665a0`; 75% at most with `3dcc0c7` ([the record](../HARDWARE-TEST-TONIGHT.md)). Not read with 1.2.4-beta1, and never with this engine |
| Load, stacks and one core with this engine | **Not known** | [Below](#on-an-fm-1) |

The second core and the chip's sine and root instructions are already in use. They aren't room to spare.

## Made beforehand, or as it plays?

Three things that could be made at build time: chosen seeds, building blocks, or nothing. Chosen seeds only improve the ones somebody listened to; ARP goes anywhere. So blocks against nothing, with the same code
and the same score (`tools/listen/forge.c`; 4,000 seeds a feel):

| feel | way | score, mean | worst twentieth | different tunes in 4,000 seeds | different rhythms | likeness to the nearest of 200 others |
| --- | --- | --- | --- | --- | --- | --- |
| drive | the first | 14.6 | -2 | 3476 | 1019 | 46% |
| drive | best of 8 | 21.7 | 19 | 3458 | 988 | 43% |
| drive | a bank of 128 | 25.0 | 25 | 128 | 100 | 84% |
| slow | the first | 14.5 | -1 | 3363 | 1280 | 47% |
| slow | best of 8 | 21.4 | 19 | 3386 | 1057 | 50% |
| slow | a bank of 128 | 25.0 | 25 | 128 | 99 | 84% |
| jagged | the first | 14.7 | -1 | 3863 | 2190 | 39% |
| jagged | best of 8 | 21.7 | 19 | 3823 | 1791 | 39% |
| jagged | a bank of 128 | 25.0 | 25 | 128 | 116 | 84% |
| gentle | the first | 14.9 | -1 | 3600 | 1287 | 42% |
| gentle | best of 8 | 21.9 | 19 | 3604 | 1166 | 43% |
| gentle | a bank of 128 | 25.0 | 25 | 128 | 108 | 84% |

The bank: 8704 bytes packed (17 a tune), CRC 549037aa

- **Best of 8, as it plays, is what the band does.** It gets rid of the poor ones and costs next to no variety.
- **The bank scores higher because the score picked it.** That isn't a better tune. What is certain is what it costs: 128 tunes a feel, where there were some 3,500, and 8.7 KB. To hear it: `render forge=2`, against `forge=0` and `forge=1`.
- **A hybrid** would add variety only by changing bank tunes as it plays, which the band already does to its own.
- **Python or C?** C. The generator and its score already are C, and run on a computer as they are. Python would be the same music written twice, and the two would drift apart. Python only makes the listening page.
- **What a bank would cost for good:** a recipe, a version and a CRC (`forge.h` has all three), and it could never be made again differently without an engine number of its own, or old creations would change.

**So: no offline pipeline.** The computer's job is to count, compare and render. It's worth another look only if listening finds a kind of tune that eight tries never find.

**How much is independent?** Per feel, some 3,500 different tunes in 4,000 seeds, from 1,000 to 1,800 rhythms. On top: 12 tellings, 5 kinds of chord plan (a new one each chapter), 6 basses over 4 figures a vibe, 9 Zeds. Each vibe uses only some of these: that's what its manner is.
**Where you'll notice repetition first:** the 12 tellings, by name, after perhaps half an hour; then Zed's lace and G's figures, which are few for each vibe; then how a chapter ends, which has two forms.

## What is written down

Versions 3 and 4 of a creation: [COMPATIBILITY.md](COMPATIBILITY.md). In short: the same 184 and 196 bytes, an engine number in a byte that had to be 0, and the mind where the loop was. Old creations are written as they were.

- **Opened again,** it starts at the first bar of the phrase it was in, with all it remembers, and with nobody touching it goes on exactly as it would have. Tested for twelve phrases, 120 tunes.
- **Lost:** a few bars' place in the phrase, yarn still in the air, a dog on his way, and what you threw in this phrase if the power goes before the next one.
- **SEQ, history, undo, a box, a file, a link** all hold the same bytes. A caught phrase is eight bars, everybody's part, and stands still. Let go, it goes on.
- **To get one:** the FM-1 starts with what it last played, which is an old tune. **Tap ARP, or hold HOME for a clean slate.** Until then you're hearing the old engine.

## In numbers

`tools/listen/study.c`. Three known things stand beside them, because a number that can't tell those from music is no use. The seeds here were looked at once, after everything was done.

| 256 bars, 12 seeds a vibe, the 8 on the shelf | the loop (1.2.4) | **the living band** | control: the same two bars | control: ostinato | control: shuffled |
| --- | --- | --- | --- | --- | --- |
| tune: the same note as 2 bars before | 51% | 20% | 100% | 60% | 2% |
| ... as 8 bars before | 31% | 36% | 100% | 100% | 2% |
| ... as 32 bars before | 23% | 10% | 100% | 100% | 2% |
| rhythm of the tune as 2 bars before | 73% | 52% | 100% | 81% | 15% |
| turns of phrase heard before in it | 72% | 68% | 100% | 100% | 27% |
| different 2-bar tunes, of the 128 | 107.3 | 85.2 | 0.8 | 1.7 | 110.8 |
| comes back after 16 bars or more as something else | 1.9 | 6.8 | 0.0 | 0.0 | 0.0 |
| different chord sequences of 8 bars, of the 32 | 3.0 | 15.8 | 1.0 | 1.0 | 32.0 |
| notes on a beat that rub against the chord | 14% | 5% | 6% | 9% | 17% |
| 2 bars without the tune | 8% | 9% | 17% | 15% | 8% |
| busiest eighth against calmest, notes a bar | 3.2 x | 2.2 x | 1.0 x | 1.0 x | 1.6 x |
| Zed plays where the tune doesn't | 70% | 84% | 92% | 91% | 76% |
| G plays with the tune | 70% | 36% | 33% | 34% | 24% |
| different bars of bass, of the 256 | 10.8 | 47.2 | 1.4 | 1.4 | 39.3 |
| two seeds: the same note in the first 8 bars | 9% | 5% | 3% | 4% | 3% |
| two seeds: the same rhythm | 47% | 26% | 23% | 24% | 21% |

| By vibe: loop, band | 2 bars before | 8 before | heard before | different 2 bars | comes back | rubs | no tune | seeds alike |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| BIG ROOM, SMALL CAT | 63%, 31% | 39%, 40% | 77%, 72% | 111, 87 | 1, 8 | 6%, 3% | 8%, 3% | 9%, 4% |
| BLACK FUR | 57%, 13% | 35%, 37% | 61%, 61% | 92, 64 | 3, 8 | 24%, 5% | 8%, 11% | 13%, 3% |
| RUST CLAWS | 4%, 5% | 4%, 35% | 80%, 67% | 118, 122 | 4, 6 | 25%, 8% | 8%, 1% | 6%, 4% |
| SUNBEAM | 62%, 26% | 38%, 45% | 72%, 79% | 105, 87 | 1, 8 | 1%, 4% | 8%, 2% | 11%, 3% |
| 3 AM | 56%, 22% | 37%, 39% | 76%, 71% | 115, 91 | 1, 8 | 28%, 7% | 8%, 5% | 9%, 6% |
| UNDER THE SOFA | 51%, 18% | 28%, 13% | 69%, 42% | 117, 47 | 2, 5 | 1%, 4% | 8%, 36% | 8%, 1% |
| RAINY WINDOW | 65%, 17% | 40%, 39% | 65%, 64% | 82, 54 | 2, 10 | 23%, 5% | 8%, 11% | 12%, 6% |
| LASER POINTER | 51%, 32% | 28%, 35% | 76%, 87% | 118, 128 | 1, 2 | 6%, 3% | 8%, 0% | 7%, 10% |

| fresh seeds | ZOOMIES 0: loop | band | ZOOMIES 100: loop | band |
| --- | --- | --- | --- | --- |
| tune: the same note as 2 bars before | 62% | 26% | 45% | 21% |
| ... as 8 bars before | 39% | 41% | 28% | 35% |
| ... as 32 bars before | 25% | 12% | 21% | 11% |
| rhythm of the tune as 2 bars before | 74% | 50% | 74% | 63% |
| turns of phrase heard before in it | 61% | 38% | 89% | 75% |
| comes back after 16 bars or more as something else | 7.6 | 4.2 | 1.1 | 3.9 |
| notes on a beat that rub against the chord | 14% | 4% | 14% | 5% |
| 2 bars without the tune | 8% | 4% | 8% | 4% |

How to read it:

- **Less of the same, and more that returns.** Half as much is as it was two bars ago, and somewhat more is as it was eight bars ago: it repeats in phrases now. What comes back after an absence more than tripled.
- **UNDER THE SOFA counts differently.** "Tune" here is Pancake's, and there it's G's: that's why two bars without it are most common there (see its row), and why it brings the other averages down.
- **It isn't noise.** Seven in ten of its turns of phrase have been heard before in the tune; shuffled, three.
- **"Different 2-bar tunes" can't tell them apart.** The loop has as many: one ghost note makes a new one. It's left in as a warning.
- **At ZOOMIES 0 the loop comes back more often** (7.6 against 4.2): with four notes in two bars, much is alike by accident. At 100 the ghosts bury most of the returns.
- **LASER POINTER** gains least in what returns, and its seeds are the most alike (10%): one bar round and round is what it's for. RUST CLAWS rubs most (8%). BLACK FUR and RAINY WINDOW leave two bars without the tune most often (11%), on purpose.
- None of these is a target. The two controls that never change score best on several.

How it got there, so nobody has to wonder: the band was tuned on seeds from 1 (`dev`), then checked on a second set (`held`), which agreed. An hour's log then showed the plain tellings taking 64% of the time, which no
number had said. That was changed twice, after looking at two sets, so the table is from a third (`last`). The vibes were then given manners of their own ([the vibes](VIBES.md)), tuned on other seeds, and the
table was made again on the same third set: twice, because a log then showed 3 AM going nearly a minute without its tune, and that was changed too. The third look was made on other seeds again, and the table made once more on the third set. The one for ZOOMIES 0 and 100 is still the second look's.

## Try it

**To hear them side by side** (needs ffmpeg, about a minute):

```bash
tools/listen/make.sh
```

It makes `app/build/listen/index.html`: the four vibes that were too alike, before and after; all eight without their names; three seeds of each; ten minutes of three; and four of them in one key, tempo and mood. Every clip is as loud
as the next, with the original beside it. The seeds were fixed beforehand. What to listen for is on the page, and in [the vibes](VIBES.md).

**To play it in a browser:** the preview on the pull request, or this, and then `http://localhost:8471/play/`. A browser that has played Zoomies there before may remember
an old tune: tap ARP.

```bash
./tests/run_site.sh && python3 -m http.server 8471 --bind 127.0.0.1 --directory app/build/site
```

The checks: `./tests/run_tests.sh` and `./tests/run_site.sh`. The band's own are `tests/band_test.c`.

### On an FM-1

Not done. To install it, listen and get back: [an afternoon with it](DEVICE-AUDITION.md). To measure it takes a "Test and build" run of the pull request's last commit, and [the measuring evening](FM1-MEASURING.md), with these on top:

1. Save every box from the Play page. **An older Zoomies can't open boxes with a new tune in them.** It says so and leaves them alone, so going back means putting the saved ones back.
2. `python3 base/tools/fm1_companion.py params`: "What plays" must say `the living band`. If the line isn't there, it's another build. If it says `the loop`, tap ARP.
3. In each vibe a minute, then RUST CLAWS and LASER POINTER for five with everything up. "Music and MIDI, longest block" is the band's line. Compare with the same build playing an old tune out of a box: same build, same minute, only the engine differs.
4. Turn MOOD fast for a minute, and open boxes one after another: that's the most it ever does at once.
5. The one-core build, the same.
6. An hour alone, in a vibe you like. Late blocks before and after, and whether you wanted to turn it off.

What would stop it: a late block that isn't a save, a note dropped on two cores, less than a quarter of a stack left.

## What it still can't do

- The tune has five notes. The other two are only in the chords and the bass.
- It hears which keys you throw and when, not how you play over ten minutes.
- One tempo, one metre. Slow and gentle vibes share more rhythms than the others.
- Nothing here knows whether it's any good.

## If it's to ship

Version 1.3.0-beta1 would be the number: tags are v1.1.0-beta1 and v1.2.4-beta1, and this is a new engine and a new save version. Before that: ears, an FM-1, event tapes of the band as fixtures
(from then on it can never change), and the site's examples. **Merging to `main` puts it in front of everybody who plays in a browser**, before any FM-1 can open what they make. `ENGINE_NOW` in `music.h` is the one line that decides what new tunes get.
