# The next ten

Ranked on 29 December 2026 from commit `72fdbaf`. Facts are in [BASELINE.md](BASELINE.md), other firmwares in [FIRMWARE-COHORT.md](FIRMWARE-COHORT.md), the thinking in [ENGINE-AND-EFFECT.md](ENGINE-AND-EFFECT.md), and how to test in [VALIDATION.md](VALIDATION.md).

Not a promise, and not one release.

## At a glance

| # | What | In the household | Score | Where | New save version? |
| --- | --- | --- | --- | --- | --- |
| 1 | [Measure the music and the machine](#1-measure-the-music-and-the-machine) | — | Gate | Tests, FM-1 | No |
| 2 | [The band answers what you play](#2-the-band-answers-what-you-play) | He threw it back | 46 | Music | **No** |
| 3 | [Share a creation as a link](#3-share-a-creation-as-a-link) | Send the box | 44 | **Website only** | No |
| 4 | [Catch what just happened](#4-catch-what-just-happened) | Wait, that one | 43 | App | No |
| 5 | [The tune develops and comes home](#5-the-tune-develops-and-comes-home) | Zed remembers | 42 | Music | Yes |
| 6 | [The bass leads into the next chord](#6-the-bass-leads-into-the-next-chord) | G gets up | 41 | Music | Yes |
| 7 | [Phrases that breathe](#7-phrases-that-breathe) | Hold still | 40 | Music | Yes |
| 8 | [Chords that leave and return](#8-chords-that-leave-and-return) | Out of the cat flap | 37 | Music, sound | Yes |
| 9 | [Put It Back, a signature effect](#9-put-it-back-a-signature-effect) | Zed put it back | 34 | Sound | Yes |
| 10 | [A longer night, with an ending](#10-a-longer-night-with-an-ending) | Another night | 33 | Music | Yes |

### How they were scored

Each from 1 to 5, multiplied by its weight, out of 50. These are **my judgments**, not measurements.

| | Music ×3 | Fits Zoomies ×2 | Noticed at once ×2 | Easy ×1 | Safe to run ×1 | Evidence ×1 | Total |
| --- | --- | --- | --- | --- | --- | --- | --- |
| 2 Answers | 5 | 5 | 5 | 3 | 4 | 4 | 46 |
| 3 Link | 3 | 5 | 5 | 5 | 5 | 5 | 44 |
| 4 Earlier catch | 4 | 5 | 4 | 4 | 5 | 4 | 43 |
| 5 Development | 5 | 5 | 3 | 2 | 5 | 4 | 42 |
| 6 Bass | 4 | 4 | 4 | 4 | 5 | 4 | 41 |
| 7 Breathing | 4 | 4 | 4 | 3 | 5 | 4 | 40 |
| 8 Chords | 4 | 4 | 3 | 3 | 4 | 4 | 37 |
| 9 Effect | 4 | 5 | 3 | 2 | 2 | 2 | 34 |
| 10 Night | 3 | 5 | 2 | 3 | 4 | 3 | 33 |

Item 1 isn't scored. It makes no music; it's first because the others are guesses without it.

## The first three, and why

1. **Measure.** One short session on a real FM-1, and a script that says how much the music repeats. It tells you whether there's room for anything in items 8 and 9, and whether items 5 to 7 did what they meant to.
2. **The band answers.** The biggest change to how it feels, in the first ten seconds. It can be built from yarn, so it saves, catches and shares with no new format.
3. **Share a link.** Small, website only, and touches nothing musical. It can go out while the FM-1 work waits for a listening test.

## Order

| Stage | Items | Notes |
| --- | --- | --- |
| **Foundations and quick things** | 1, 2, 3, 4 | 3 depends on nothing. 1 and 2 can overlap. 4 is separate from both |
| **Deeper music, in one save version** | 5, 6, 7, then 8 and 10 | 6 and 7 are independent of each other. 8 is easier after 6. 10 needs 5. Hold the release until those going in share the one format change |
| **Exploring** | 9; from item 3, the QR code | 9 needs 1's measurements and is better after 5 |

Compatibility for 5 to 10 works the same way each time: [an engine number in the creation](ENGINE-AND-EFFECT.md#compatibility-once), so everything already made plays as it does today.

## Urgent, and separate

Reliability questions, not features. They come before a wider release whatever happens here:

- The way home from Zoomies to M-VAVE's firmware, on a real FM-1.
- Saving on a B36014 FM-1. None has been tried.
- An hour's run.
- The website's installer on a real FM-1.
- **Files over a real cable.** The sharing page has only met a simulated FM-1. Item 3 is safe without it, but its FM-1 half isn't proved.
- The dip in the sound when it saves: softer, not gone.
- Out-of-date lines in PLAN.md ([list](BASELINE.md#8-where-documents-and-code-disagree)).

---

## 1. Measure the music and the machine

**Problem.** Nobody can say what a feature costs on an FM-1, or whether a change made the music develop or just made it busier.

- **Before:** "75% at most, on one unit." The tests check that rules hold, not that anything goes anywhere.
- **After:** a table for each vibe: load on two cores and on one, time for each stage, stack left. And a page of numbers saying how much four minutes of music repeats.
- **First 10 seconds / after 20 minutes:** a player notices nothing. That's correct.

**Why here.** FM1 Dark documents a repetition script and Berlinan tests its music against a reference. Zoomies prints notes per bar and stitches astray, but has no measure across bars or parts, and no per-stage timing. **Not already there:** `load.h` has one smoothed figure and a late count.

**How.** Host: extend `tests/music_test.c` to print, for fixed seeds, the similarity of each two-bar phrase to the theme and to the one before, gaps, chord-tone share, and returns. FM-1: a measuring build only, reading the platform's tick counter around voices, waiting for core 2, pads and bass, wet and the rest in `snd_render()`; keep the highest and a running average; show them through `load.h`'s parameter list.

**Interface.** None on the instrument.

**First slice.** The host script, plus one evening reading the counters that already exist. **Depends on** nothing. **Effort:** small. **Unknown:** how much measuring disturbs the timing; compare late blocks with and without. **Reduce it** to whole-block times for each core if stage timing disturbs anything.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Unknown, measuring build only | Estimated: under 200 bytes | Estimated: under 2 KB | None | Written in the interrupt, read whole by the main loop |

**Touches:** seeds, catch, undo, saves, creations, MIDI, pets, browser: none.

**Done when**
- All 8 vibes have figures for two cores and for one, from a real FM-1, with the build named.
- The release build is byte for byte what it was without the measuring option.
- The same seed gives the same report twice.

**Check:** the protocol in [VALIDATION.md](VALIDATION.md#on-an-fm-1).

---

## 2. The band answers what you play

**Problem.** Yarn is repeated back exactly, then fades. You're adding to the music, not playing with anyone.

- **Before:** you play three notes. They bounce, loop, and are gone in about 17 bars.
- **After:** you play three notes and stop. Next bar Pancake throws them back in **your** rhythm, a little higher, landing on home.
- **First 10 seconds:** press three keys, get an answer. **After 20 minutes:** you've learned to leave gaps for him.

**Why here.** NACHTFAHRT, GIO-1, Seamonster Choir and PurpleMonkey all answer the player, so it works on this instrument and **isn't new**. What's ours is who answers and how. **Not already there:** `music_drop()` and `play_step()` only replay yarn at the pitch and step it was thrown.

**How.** Remember up to 8 drops, each with its step and key. When you've left half a bar with nothing and there were at least two, copy the rhythm 16 steps later round the loop. Move the notes one or two steps in the direction you were already going, and end on home. Write the answer into `drop[]` and `keep[]` **as yarn**, in empty places only. Then it's saved, caught, shared and faded by code that already exists.

**Where.** `music_drop()` line 229 and `play_step()` in `music.c`; a new "who answered" time for the room; `play_look()` already copies the music for the screen.

**Interface.** No new control. Pancake looks up while you play and bats a ball back when he answers. The card for the white keys gains "Stop, and Pancake answers." The screen reader says it in that card, not every time. If Pancake is in bed, nobody answers.

**First slice.** Pancake only, one rule, never in a caught loop. **Later:** Zed and G's versions. **Depends on** 1 for judging, not for building. **Effort:** medium. **Unknown:** the right pause; whether a fast player is answered too often. **Drop back** to exact repetition an octave up if the moved notes sound like mistakes.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: tiny, integer, only on a step | Estimated: about 40 bytes in the music, copied each frame | Estimated: about 1 KB | None. The answer waits for its bar on purpose | Stays in the interrupt, like yarn. **Voices** are the shared limit: the three-at-once rule already covers yarn |

| Affects | How |
| --- | --- |
| Seeds | No. A tune nobody touches plays as before |
| Catch | Answers already on the thread are caught. No new ones while caught |
| Undo | As yarn today: no step of its own unless caught |
| Saves, older versions | **No format change.** An answer is ordinary yarn, so 1.1.0-beta1 can open it |
| Existing creations | Unchanged until you play into them |
| MIDI | Channel 1, like yarn |
| Pets, browser | His mood already decides how long yarn stays. Same code in the browser |

**Done when**
- For 500 random phrases: every note fits the mood, the rhythm is the player's, nothing you threw is overwritten, and the last note is home.
- One key alone is never answered. Mashing gets one answer, not a pile.
- The untouched music for the test seeds is identical, event for event.
- Three people who aren't told about it notice within a minute that something answered them.

**Check:** host tests; a simulator script; then play it on an FM-1 at the slowest and fastest vibes, ZOOMIES at 20, 50 and 90.

---

## 3. Share a creation as a link

**Problem.** To share something you save a file, find it, attach it, and hope they know what to do with it.

- **Before:** `cozy-loaf.zoomies` lands in Downloads.
- **After:** **Copy a link**, paste. They open it, see COZY LOAF, and play it.
- **First 10 seconds:** a friend's tune in your browser with nothing to install. **After 20 minutes:** you've changed it and sent it back.

**Why here.** BeepBox has long carried songs in the address. Tuna links to its pieces, and FRASIL runs a full community library for an FM-1. A whole living creation small enough to **be** the link is the distinctive part. **Not already there:** `?try=` opens only the site's own four. Full study: [SHARING.md](SHARING.md).

**How.** Put the 196 bytes after `#z=` in URL-safe base64, 296 characters in all. On opening, decode and pass to the existing `look()` and card.

**Where.** `site/js/play.js` (the `asked` code at the end, `lookInBoxes()`, `drawCard()`), `site/js/look.js`, one reader in `app/web.c` for "caught", `tests/share_test.mjs`, `tests/site_test.py`.

**Interface.** A button beside Save, for what's playing and each box. "Link copied" is spoken. The card says **Caught** or **Still wandering**. Nothing plays until pressed. No change on the FM-1.

**First slice.** Copy and open. **Then,** as separate decisions: "Open your boxes" on plugging in; a shelf of six chosen creations; a QR code on the FM-1. **Not** a hosted library. **Depends on** nothing for the browser; on a real-cable test for the FM-1. **Effort:** small. **Unknown:** chat apps that cut long links; iPhones opening it inside an app. **Drop back** to files if links are often broken.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| None on the FM-1 | None on the FM-1 | None on the FM-1. The website build grows a little | None | Reads through the present USB files |

| Affects | How |
| --- | --- |
| Seeds, catch, pets, MIDI | No |
| Undo | Opening one uses today's, one step |
| Saves | Version 1 links must open for ever |
| Browser and FM-1 | Same notes; sound very close, not identical |

**Done when:** the list in [SHARING.md](SHARING.md#done-means).

**Check:** `tests/run_site.sh` with new cases for good, cut, long, foreign and newer links; then real phones, chat apps and a screen reader.

---

## 4. Catch what just happened

**Problem.** By the time you think "that was good", the boys have moved it.

- **Before:** you press SEQ and catch the bar after the good one.
- **After:** press SEQ and **keep holding**. It steps back: this time round, the one before, the one before that. Let go on the right one.
- **First 10 seconds:** SEQ works as it always has. **After 20 minutes:** you stop hovering over it.

**Why here.** Catch is the heart of Zoomies, and a wandering tune is exactly where you need it late. Marbles makes how far you repeat the past a main control. **Not already there:** only the present can be caught; undo returns to before a big change.

**How.** Each time the loop comes round, the main loop keeps a copy of the phrase from `seen`. Keep the last eight. SEQ's press catches as now; each further half-second held swaps in the one before through `play_become()`.

**Where.** `catch_it()` line 635 and `input()` in `app.c`; `music_take()`, `music_put()`. SEQ's hold is free, and its tap acts on the way down, so the tap doesn't slow.

**Interface.** The screen shows the threads as a stack: "one time round ago". The screen reader says the same. The SEQ card's last line becomes "Hold: go back." In a caught loop, SEQ lets go and holding does nothing.

**First slice.** Two steps back. **Depends on** nothing. **Effort:** small to medium. **Unknown:** the tune can change up to four times in one time round, so what's kept is how it stood at the **end** of it. Check that people feel they got what they heard. **Reduce** to one step back if the stack confuses.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: a small copy once in two bars, main loop | Source-derived: 8 × 176 bytes, about 1.4 KB | Estimated: about 1 KB with words | None | Uses the present copy and the present "become". No new sharing |

| Affects | How |
| --- | --- |
| Seeds | No |
| Catch | Same result, chosen from the past. Sound knobs stay where they are |
| Undo | One step back to before SEQ, however far you held |
| Saves, creations, MIDI, browser | No change. The history isn't saved |
| Pets | Counts as one catch |

**Done when**
- A tap behaves as today, to the tick.
- Each of the eight comes back exactly as it was kept.
- A new tune, vibe, opened creation or file clears the history.
- No note is left on when it swaps.

**Check:** a simulator script beside `app/tests/undo.txt`; `midi_test`; then ten people asked to "catch that one".

---

## 5. The tune develops and comes home

**Problem.** The hook is the same for the whole song. The harness found it no further from home after 640 bars than after 40.

- **Before:** "everybody" and "zoomies" are the same tune with more notes.
- **After:** the breather plays half of it twice, like a question. Zoomies answers with it turned round. Then the theme comes back whole, and you recognise it.
- **First 10 seconds:** the same as today. **After 20 minutes:** you could hum it.

**Why here.** FM1 Dark, MIN-1, NACHTFAHRT and GIO-1 all describe limited change and a return. Zed already guards `home[]`, so she becomes the keeper of a theme. **Not already there:** `PART[]` changes who rests and how lively; nothing else changes the hook except `knock()`, `tidy()`, SURPRISE and opening something.

**How.** At each part, work out a version from the theme: repeat the first half, move by a scale step, turn upside down around home, or thin it. No more than a third of the sounding steps differ. The boys' mischief goes on top. Zed still puts back what they knock, to **this part's** version. Details in [the design](ENGINE-AND-EFFECT.md#1-home-is-a-theme-not-just-a-safe-place).

**Where.** `new_bar()` where the part changes, `music_at()`, `tidy()`, `astray()`, `music_take()`.

**Interface.** None to learn. The thread shows the version. Black key 5's card can say "the tune comes and goes too". In loop mode there's no development.

**First slice.** One change, in one part: the breather's question. Listen for a week. **Depends on** 1's repetition numbers. **Effort:** large, mostly listening. **Unknown:** which versions sound meant. **Give up on** any version listeners call "a different tune".

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: small, once a part, integer | Estimated: up to 128 bytes for the present version | Estimated: 1 to 2 KB | None | Inside the interrupt, as now. Do it over several steps if it's not trivial |

| Affects | How |
| --- | --- |
| Seeds | Same first theme; later parts differ. **Needs the engine number** |
| Catch | Catches the version you hear, exactly. That becomes the theme when you let go, as now |
| Undo | No |
| Saves | New version. The part must be saved for a wandering song too, or it reopens elsewhere |
| Existing creations | Play as today |
| MIDI, browser | Same events |
| Pets | Zed's mood changes how hard she tidies, not the theme |

**Done when**
- Every version 1 creation in the tests gives the same events as before.
- In every seed tested, the theme returns whole at least once in 44 bars and no part exceeds the limit.
- In a blind test, more listeners say "it went somewhere and came back" than for the old engine.

**Check:** host numbers, then the listening test in [VALIDATION.md](VALIDATION.md#by-ear).

---

## 6. The bass leads into the next chord

**Problem.** G plays only the root. Chords change under him without any pull.

- **Before:** root, root, root, new root.
- **After:** in the last beat before a change he steps towards the next one. When he's grumpy, he doesn't bother.
- **First 10 seconds:** the first chord change feels meant. **After 20 minutes:** you hear the corner coming.

**Why here.** Ombak describes parts heading for the player's next note. **Not already there:** the only other bass notes are octaves (`bass()`, line 268).

**How.** On the last one or two eighths of a chord's second bar, play a note of the mood that lies between this root and the next, or just beside it. Never one that clashes with the tune's note on that step. The next chord is known: `ROOTS[mood][(chord + 1) % 4]`.

**Interface.** None. G gets up a moment early. His card can say so.

**First slice.** One note, for the three moving bass patterns. Leave the held bass alone, where a step would cut a long note short. **Depends on** nothing. **Effort:** small. **Unknown:** whether it muddies slow vibes. **Leave it out** of any mood where it sounds wrong.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: negligible; no more bass voices | None | Estimated: a few hundred bytes | None | None new |

| Affects | How |
| --- | --- |
| Seeds, saves, existing creations | **Needs the engine number**, even for caught loops, whose bass is worked out as it plays |
| Catch | Same every time round |
| MIDI | Channel 3, never more than one note at once |
| Pets | Content: he leads. Grumpy: roots only. Moods held off: the seed decides |
| Undo, browser | No difference |

**Done when**
- The bass is always on the root on the first beat of a chord.
- No approach note is a semitone from the tune's note on that step.
- Nobody describes the bass as "wrong" in a listening test; most prefer it.

**Check:** host test over all moods, keys and basses; then real speakers. The FM-1's own won't show it.

---

## 7. Phrases that breathe

**Problem.** Notes arrive at an even rate for ever. There are 36 rhythms for a feel at most, and no pause as long as a bar.

- **Before:** every two bars is as full as the last.
- **After:** a phrase stops early. Zed drops one sparkle into the space, or nobody does, and the next phrase lands harder.
- **First 10 seconds:** a clearer tune. **After 20 minutes:** less tiring.

**Why here.** SAMSARA and ZEN-1 describe ebb and rests; Ombak's players take over when you stop. **Not already there:** `TRIP` can miss a note by chance and song parts rest whole pets, but nothing ends a phrase.

**How.** Give the two-bar hook a shape: some seeds stop at the third beat of bar 2, some leave bar 1's end open. Add a small second set of rhythms, written by hand for each feel. Give Zed's sparkles a preference for the gaps.

**Where.** `RHYTHM` line 9, `knit()` line 146, the sparkle choice.

**Interface.** None. ZOOMIES still fills gaps as it goes up, and that must stay obvious.

**First slice.** Endings only, no new rhythms. **Depends on** 1 for judging. **Effort:** medium. **Unknown:** when space sounds like a fault. **Reduce** to the slow and gentle feels if fast ones lose their drive.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: none, or slightly less with fewer notes. Not measured | None | Estimated: under 500 bytes | None | None |

| Affects | How |
| --- | --- |
| Seeds | **The same seed gives another tune.** Only with the engine number |
| Existing creations | Old ones keep the old knitting |
| Catch, undo, MIDI | No |
| Pets | Zed's place in the music gets clearer |
| Browser | Same |

**Done when**
- About half of new tunes have a gap of 6 to 12 sixteenths at a phrase's end.
- ZOOMIES at 0, 20, 40, 60, 80 and 100 still gives more notes at each step.
- Old seeds with engine 0 are unchanged.

**Check:** the notes-per-bar test that exists, 200 seeds by numbers, 30 by ear.

---

## 8. Chords that leave and return

**Problem.** The same four chords, two bars each, for ever.

- **Before:** after a minute you know every change that will ever come.
- **After:** now and then the third chord is a different one, and the fourth brings you home.
- **First 10 seconds:** the same. **After 20 minutes:** still curious.

**Why here.** FM1 Dark documents leaving by up to two chords and returning; David's choirs describes moving voices by small steps. **Not already there:** `ROOTS` is fixed, and `chord()` rebuilds every chord from its root.

**How.** Write one or two alternatives for the third and fourth chord of each mood. After three plain times round, use one for a single time, chosen from the seed and the round. Arrange the pad's three notes so that each moves as little as it can.

**Where.** `music_bass()` line 87, `chord()` line 255, `music_degree()`; the pad in `sound.c` line 519.

**Interface.** None. Mr. Pickles rolls over.

**First slice.** Smooth movement of the pad with the present chords, then one alternative in one mood. **Depends on** 6, so the bass can lead to the chord that's really coming. **Effort:** medium. **Unknown:** pad glide as notes move. **Keep only the smoother pad** if alternatives sound like errors with five-note moods.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: negligible; the same three pad notes | Estimated: 3 bytes for the last chord | Estimated: under 500 bytes | None | None |

| Affects | How |
| --- | --- |
| Seeds, saves, creations | **Needs the engine number** |
| Catch | A caught loop must not change chords. `round` stops when caught, so choosing by `round` holds it still |
| MIDI | Channel 4; watch note-offs as chords overlap |
| Undo, pets, browser | No |

**Done when**
- It never leaves twice running, and always returns to the first chord on time.
- The pad's notes move less in total than today, over every mood.
- No clash between tune and bass on a beat, tested in all moods and keys.

**Check:** host test, `midi_test`, then a long listen with only the pad and tune.

---

## 9. Put It Back, a signature effect

**Problem.** Zoomies sounds good, but nothing in the sound is only Zoomies.

- **Before:** Zed repairs a note and you'd never know.
- **After:** the room is drawn backwards into the note, and it lands.
- **First 10 seconds:** perhaps once. **After 20 minutes:** you can hear how hard she's working.

**Why here.** It makes the engine's oldest habit audible. I found nothing like it in the 25 firmwares read; I didn't search effects in general. **Not already there:** no effect reads the past, and only PUMP and the drop follow the music.

**How.** Read the echo's memory backwards for up to half a second, timed to end on the note Zed repairs. The [full design](ENGINE-AND-EFFECT.md#a-put-it-back-recommended) has the flow, and two alternatives.

**Where.** `tidy()` and `swat()` in `music.c`; a new event; `wet_step()` line 619 in `sound.c`.

**Interface.** No new control: it follows ECHO, so a dry sound stays dry. Zed winds the thread in. ECHO's card adds a line. The screen reader isn't told each time; it would never stop.

**First slice.** One mono swell, only at ZOOMIES above 30, never twice in a bar. **Depends on** 1; better after 5. **Effort:** medium to large. **Unknown:** cost and whether it's good. **Give up** if listeners can't tell properly timed swells from randomly timed ones.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| **Unknown.** First core, half rate. Profile in Rust Claws and Laser Pointer, the two heaviest on record | Estimated: under 100 bytes; reuses the echo | Estimated: about 1 KB | None added. The swell must be decided up to half a second ahead | Music and echo are both in the audio interrupt on core 1. Nothing new is shared with core 2 |

| Affects | How |
| --- | --- |
| Seeds | The repair happens later than now, so **needs the engine number** |
| Catch | Zed doesn't tidy a caught loop, so it's silent there. Decide whether that's a pity |
| Existing creations | No effect in them |
| MIDI | Nothing sent |
| Undo, pets | No; her mood already changes how often she tidies |
| Browser | Same C, slightly different sound |

**Done when**
- The swell ends within one 32-frame step of its note at every tempo from 40 to 220.
- No click when it starts, stops, meets a drop, or ECHO is turned to nothing halfway.
- Highest load stays under the agreed limit in all vibes, and one-core FM-1s still play.
- In a blind test, listeners prefer the timed version to the shuffled one.

**Check:** host sound tests, then an FM-1 for the cost **before** any polish, then ears.

---

## 10. A longer night, with an ending

**Problem.** The song is 44 bars, 1:18 to 2:19, in the same order for ever. It never wakes up again and never ends.

- **Before:** settling down leads straight back to the second part.
- **After:** the night settles, holds a last chord, goes quiet for a bar, and wakes with the theme you know and one thing different.
- **First 10 seconds:** the same. **After 20 minutes:** several nights, each with a shape.

**Why here.** FM1 Dark, SAMSARA, Tuna and GIO-1 all document longer forms. **Not already there:** after the last part, `new_bar()` goes to part 1, not 0. There's one order.

**How.** Write three orders. At the end, choose the next from the seed and how many nights have passed. Change one thing: who wakes first, or which version of the theme leads.

**Where.** `PART[]` line 19, `new_bar()`, `music_top()`.

**Interface.** The room's light can dim at the end. Black key 5 still chooses a loop, which stays for anyone who wants no surprises. An incoming clock is never slowed or stopped.

**First slice.** An ending and a proper waking up, same order. **Depends on** 5. **Effort:** medium. **Unknown:** whether people think it broke when it goes quiet. **Reduce** to the ending without silence.

| CPU | RAM | Flash | Buffers, latency | Concurrency |
| --- | --- | --- | --- | --- |
| Estimated: negligible | Estimated: 2 bytes | Estimated: under 500 bytes | None | None |

| Affects | How |
| --- | --- |
| Seeds, existing creations | Song order changes, so **needs the engine number** |
| Saves | Which part and which night should be saved, or a reopened song starts its night again |
| Catch | Holds its part, as now |
| MIDI, clock | Bars stay in step with a leader. No tempo changes, no Stop |
| Undo, browser | No |
| Pets | They may sleep and wake with it. Their moods never lock it |

**Done when**
- The quiet is never longer than a bar, and the screen says why.
- Four nights in a row aren't the same.
- The drop still comes at the end of a breather.
- An hour's run has no late blocks beyond saves.

**Check:** a sixteen-night host run printing its shape; an hour on an FM-1 with someone doing something else in the room.
