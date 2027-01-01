# The music: four patterns, and what you throw into them

How the tune is made and what a player's notes do to it. The code is `app/music/`; `tests/music_test.c` and the scripts in `app/tests/` check it.

## How it works

**A step** is one byte: a value (0..31), an accent (0..3) and a gate. **A pattern** is up to 32 steps for the tune and 16 for the others, with a length and a head. The four: *the tune* (Pancake), *sparkles* (Zed), *bass* (G), *chords* (Mr. Pickles: a one-bar rhythm, and a cycle of one to eight chords). UNDER THE SOFA swaps two jobs: G plays the tune pattern, and Pancake the short answers.

**A premise** is what a seed decides, each part of it apart from the others: onset family (nine), contour (eight), the four lengths, how many chords and how long each lasts, what G does with the tune (lock, gaps, pulse, hold, off-beat, own cycle, threes, walk), what Zed does (bells, follow, own figure, gaps, doubling, drip), how the chords are played, register, who begins, and which part of the song it opens on. A vibe says which of these it allows, so a place still has a character.

**One pulse.** Every head moves one step on every sixteenth, whatever its length. Swing and part timing move sounds, not heads. An outside clock therefore still means what it says.

**TANGLE** is one knob in front and five numbers inside: how likely a change is, how large, whether gates may change, how hard things are pulled home, and which steps are anchors.

| TANGLE | Changes | Rhythm | Comes home | Anchors |
| --- | --- | --- | --- | --- |
| 0 | none at all | fixed | nothing to come home from | all |
| to 50 | few, a step or two up or down | fixed | yes, while Zed is up | strong accents |
| 51 to 60 | more, larger | starts to change | yes, while Zed is up | strong accents |
| above 60 | many | changes | not until you turn it down | the first step |

**What 0 locks, exactly:** every pattern's notes, accents and rhythm, the chords, and new parts at chapters. **What stays free:** LEAP and TRIP if they are up (they change how a step is *played*, never what is stored), who plays when (SONG; black key 5 stops that), ZOOMIES, lengths sliding against each other, and yarn still in the air. SEQ holds LEAP, TRIP and the song still as well.

**Capture.** Three things that are easily confused:
* *Freezing the patterns* is what SEQ does. All of them hold still with their lengths, so 12 against 16 goes on sliding, exactly, for as long as you like.
* *Looping an excerpt* (these 8 bars, again and again) it does **not** do. With 31 against 16 that would cut the pattern somewhere, or need its common multiple.
* *Storing a starting point* is what a box does: the patterns, homes, lengths, chords, where every head was at the start of the bar, and the bar count that luck depends on. Opened, it carries on from there.

**Learning.** Every note you throw sounds, bounces and fades: exploring costs nothing. Throw a phrase of three or more notes *again*, the same keys in about the same rhythm (one wrong note is forgiven; one key over and over is not a phrase), or throw his answer back at him, and that is how you say "that one": it becomes the tune, home included, and everything coupled to the tune follows. Nothing else is learned. With no player at all, the patterns develop by TANGLE and chapters.

**Limits.** Every loop in the audio path is bounded by a pattern's length (32), a table, or the event queues (16 a tick, 24 waiting). Notes that should come early are handled by thinking 6 ticks before a step and waiting; nothing looks further ahead. No heap, locks, I/O or floating point in it.

## What you throw comes back

**Loose yarn is thought of again two bars after the step you threw it on, four times in all.** More often while Pancake is cheerful, as before. It is **not** always heard. It keeps still, as it always did:

| When | Why |
| --- | --- |
| The tune plays that key on that step itself | One is enough. It goes by the key, so in LASER POINTER the tune's may be an octave off |
| Mr. Pickles is on his way | Everybody stops for him: [the drop](#the-drop) |
| Two thrown notes are on that step already | A rule of the music's: [two different limits](#two-different-limits) |
| An FM-1 is short of time | Not the music's doing: [the same place](#two-different-limits) |

And it ends early when the air is cleared: HOME, a Start from outside, a tune he learned from you, a new tune, a box or a file opened. PLAY only makes it wait. It isn't saved.

#### The drop

REC asks for him, and in SONG he also comes by himself. He gets up on the next bar line. **That one bar is his:** nobody else plays, only a run that climbs, and then nothing, so that the landing has something to land in. Your returns are part of what goes quiet.

| While he is on his way | |
| --- | --- |
| A return, yours or Pancake's | Silent. **That turn is gone, not put off:** one of the four is used up. The others come when they would have |
| A key you press | Sounds at once, bounces, and hangs in the loop like any other. **Except in the last eighth before he lands:** the whole output is muted there (a quarter of a second at 124), so you don't hear the key's beginning. It still goes out over MIDI, and it still comes round |
| What still bounces | Goes on, up to that last eighth |
| Before he gets up, and from the landing on | As always |

**What the screen says:** MR. PICKLES, *has heard something*, from REC until he lands; then *!!!*. Your rings stay and so does *yours 3*, so it's plain they aren't lost. A ring turns solid white when it sounds, and in his bar it doesn't: it only gets a size smaller. Nothing says that a turn was left out, or why.

#### Two different limits

| | Two on a step | Short of time |
| --- | --- | --- |
| Where | `yarn()` in `app/music/music.c` | `app/load.h`, and the voices in `app/sound/sound.c` |
| What it counts | Thrown notes on one sixteenth: bounces, returns, Pancake's answers. Bounces go first | Everything on the six voices, whoever plays it |
| When | Always, on every machine, the same each time | Only when a block of sound takes more than 88% of the time there is. Then 5, 4, at least 3 voices |
| What goes | The third note is never asked for, and isn't sent over MIDI. That turn is used up | The note **is** asked for, and sent over MIDI. It takes the quietest voice, so something is cut short: perhaps the return, perhaps another |
| How you'd know | Two notes of yours are heard on that very step | *Times a note had to go* went up. It counts how often the limit was lowered, not notes |

#### HOME, and HOME again

The first takes yours and Pancake's out of the air. The second, within ten seconds, puts back every ring: the same key, on the same step, still yours or still his, with as many turns to go. Three things stay away on purpose. **"You",** because that means *just thrown*, and they weren't. What was still bouncing. And what Pancake remembers of the phrase, so putting it back doesn't count as showing it to him.

**Not touched:** after 250 days at 124 without a break, the count of ticks starts over and the beat slips.
