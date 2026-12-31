# One key press

What happens between a finger on a white key and a ball of yarn, a note and a cat who is interested. It's the quickest way to see how the parts
fit.

## Who does what

Two things run. The **main loop** draws the screen, reads the panel and saves. The **audio interrupt** breaks in every 5.8 ms, needs 256 more
frames of sound, and cannot be late.

| | Main loop (`app.c`) | Audio interrupt (`play.h`) |
| --- | --- | --- |
| Owns | Your settings, the pages, undo, the boxes, the household | The music as it is right now (`mus`), MIDI out, the clock coming in |
| May | Draw, write to flash, take its time | Work out the next notes and make the sound. Nothing else |

All of this is on the first core. The second only works out four of the six voices, inside `snd_render`, and is done before that returns. The interrupt runs whole between two instructions of the main loop, so the main loop may see things change under it, and the
interrupt never does.

## The journey

1. **The key goes down.** fm1-base reads the panel. `app_frame()` sees a new key and asks what it means just now: a question for a cat if GLO is held, a box on
   the boxes page, a tap of the tempo at THE BAND, or yarn.
2. **The main loop asks.** It doesn't touch the music. It puts a request in a small queue: `play_ask(CMD_DROP, key)`. Only the main loop moves the
   queue's writing end, only the interrupt moves its reading end, so nobody waits. If it's full the request is dropped and noticed
   (`play_missed`), and the settings are sent again whole.
3. **The interrupt picks it up,** at the start of the next block: `play_cmds()` calls `music_drop()`.
4. **The music decides.** `app/music/` turns the key into a step of the current scale, which is why it can't be wrong. It sounds the first note at once,
   and works out where the ball bounces, in time. Thrown twice, the phrase is written into the tune's pattern.
5. **Events come out.** The music makes no sound. Each tick it lists events: a note, a sparkle, a bass note, a hush.
6. **`play_events()` plays them twice:** to the sound (`snd_note()`), and to USB as MIDI, only when there is room left to send the note-off as well.
7. **The sound is made.** `app/sound/` renders 256 frames, limited so nothing can get out of hand.
8. **The room catches up.** On its next frame, the main loop takes a whole copy of the music under a short lock (`play_look()`) and draws from the copy: the
   yarn, the thread, whoever is looking. Drawing never changes the music.
9. **It's remembered.** The key marks your place as worth saving, and tells the household someone is playing.

## The music itself

Four patterns go round over one pulse and one harmony: the tune, the sparkles, the bass, and a rhythm for the chords. Each has a length, a place it is at, a home, and a TANGLE of its own (`app/music/music.h`, `phrase_t`). A step is thought about
6 ticks before it sounds, so that somebody can play a little early; what it becomes waits in a queue of 24. That is also when a step may change: just before you hear it, never in secret. All luck is a number worked out from
the seed, the bar and the step, so the same creation plays the same way anywhere. What each place allows is a table (`app/music/worlds.h`). Why it has this shape: [the design](design-by-playing/DESIGN.md).

A note that comes in over MIDI goes the way of a white key (`play_visit()` in `play.h`), if notes from where it came are let in (`visit_from`; hold FX): from one keyboard at a time, at most eight each half second, and never with a say over tempo or key.

What the music may ask of the sound, and what any voice has to do for it: [the sound's contract](design-by-playing/SOUND.md). To measure it: [the lab](design-by-playing/LAB.md).

## Rules for the interrupt

- No flash, no drawing, no waiting for anything, no loops whose length depends on the player.
- It owns `mus`. The main loop reads a copy and asks for changes.
- A whole creation arrives in one go (`play_become()`): all of it, or none of it yet.
- The music uses whole numbers only, so a seed gives the same tune on every machine. The simulator and the FM-1 can then be compared note for note.

## Keeping things

Erasing flash stops everything on the chip, the interrupt too, for longer than one block of sound lasts. So the sound is faded out
and in around a save (`dip` in `app.c`), and saves are kept rare while it plays: boxes when you pack them, your place once you've left things alone for ten seconds, five
minutes apart at least (`PLACE_APART`), and what the pets remember along with either, or every half hour. Napping, it's all written at once. Each save goes to a second copy, and
the first is left alone until the new one is whole.

A creation is written byte by byte, with a version and a checksum, never as a C struct. `app/save/creation.h` has the layout.
It holds the notes themselves, not a recipe for them, so what the code learns later doesn't change a kept tune: [the contract](implementation/COMPATIBILITY.md).

## Files and the website

fm1-base's companion protocol carries files over USB: file 0 is what's playing, 1 to 16 are the boxes (`app_file_*` in `app.c`). Something coming in
is gathered, checked whole, and only then used. A box answers "done" once it's in flash.

The website uses that same protocol for both kinds of Zoomies:

```
site/js/play.js    the buttons
      carry.js     read, play, pack: over fm1-base's companion.js
      look.js      what is in a file? asks app/web.c, inside the browser version's app.wasm
      keep.js      the last two minutes as a WAV, once somebody starts it (keep-the-sound/README.md)
```

To an FM-1 it goes over Web MIDI. To the one in the browser, over the instrument's own USB MIDI, straight through its frame. The page has no reading of the
format of its own: names, checks and limits all come from the C that runs on the FM-1. Whether an FM-1 can have a creation is asked of its own list of numbers (`app/load.h`), which
names its vibes and what plays, and never worked out from a version number. Where that list proves nothing, the page sends it and the FM-1 decides.
