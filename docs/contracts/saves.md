# Saves: what is kept, and what stays the same

What a creation holds, which versions open which, and what happens to a box that can't be read. The layout is in `app/save/creation.h`. `tests/save_test.c`, `tests/boxes_test.py` and `tests/share_test.mjs` hold all of this to its word.

## The format

One engine, one format: version 5 (`SAVE_VERSION`), engine 3 (`SAVE_ENGINE`). A creation is 238 bytes: the four patterns as they are and as they were at home, their lengths and TANGLEs, where each one is, the chords, the bar, the seed that luck goes by, the place, and every knob. A file is that with "ZOOM", a version, an engine and a checksum: 250 bytes. A link holds the same bytes as a file. Everything is written byte by byte, little end first, never as a C struct.

1. **The notes are kept, not a recipe for them.** So places and new ideas may get better, and what is kept doesn't change.
2. **What happens to a kept tune afterwards does go by the code:** how it strays, how a step becomes a note over a chord, when it sounds. A change to that is another `SAVE_ENGINE`. `kept()` in `tests/save_test.c` plays four creations from this version's beginning (`tests/fixtures/v5/`) for 64 bars and compares every event. Those fixtures are never edited.
3. **A save holds where the knobs are, not how it sounds.** A change to the sound behind a place changes what kept creations from there sound like, with nothing in the file to say so. It has been done on purpose a few times ([the sound](sound.md)); it must never happen by accident, and `python3 tools/lab/steady.py <tag> now` shows whether it did.
4. **What can't be read is called what it is:** cut short, not ours, from an older Zoomies, from a newer one, damaged, or nonsense under a good checksum. Nothing is changed by any of them, and nothing is cut down to fit.
5. **A newer Zoomies' boxes in flash are left alone,** and can't be written over by this one.
6. **There is one reader.** The browser runs the same C, and the website asks it what is in a file (`app/web.c`). No page parses the format itself.

What is in no save at all: yarn in the air, anything done with PAWS ON (bends, the room, a finish, a rhythm), a sound note's request, undo, and the last bars SEQ can go back to.

## Who opens what

| Made by | Opened by 1.4.0-beta1 or newer |
| --- | --- |
| 1.4.0-beta1 or newer | Opens. Nothing about the bytes has changed since. The same knobs can sound a little different from one release to the next: the release notes say where |
| A newer Zoomies than the one opening it, from a place or a version it doesn't know | Refused before anything playing or saved is touched: "from a later Zoomies". Boxes like that in flash are shown crossed out and locked, and are there again after an update |
| 1.3.0-beta1 or older (versions 1 to 4) | Not opened. Those held a loop, or an earlier engine's state, and this engine can play neither |

**The first start over 1.3.0-beta1 or older** says A FRESH START, begins a new tune, and writes its two objects anew: *your place* and *the sixteen boxes*, now empty. Once. How well the pets know you has its own format, which hasn't changed, and stays. Nothing else on the FM-1 is touched: not its calibration, its settings, the bootloader or another firmware's data.

**Going back to an older one** is a matter of the format and the engine, never of the release's number. Everything from 1.4.0-beta1 on writes version 5, engine 3, with the same nine places, so each opens what the others keep, and it may sound different. A later version is refused, and so is a file, a link or *your place* from a later engine. **The sixteen boxes name their version but not their engine:** a new `SAVE_ENGINE` needs a new `SAVE_VERSION` too, or an older Zoomies would open them as its own.

**Going back to 1.3.0-beta1 or older** works badly: it calls the newer boxes "from a later Zoomies", leaves them alone, and so can't save its own boxes or its place either.

**The website is ahead of the FM-1** between a merge and a release. A creation made there may then be refused by an FM-1 with an older Zoomies. Whether an FM-1 can take one is asked of its own list of numbers (`app/load.h`), never worked out from a version. The site's examples (`site/make_examples.py`) are made so that the release people install opens them.

## When it is written

Erasing flash stops the chip, the audio interrupt too, for longer than a block of sound. So the sound dips around a save (`dip` in `app/app.c`), and saves are kept rare while it plays: a box the moment it is packed; your place once the controls have been left alone for ten seconds and at least five minutes after the last one (`PLACE_APART`); what the pets remember along with either, or every half hour. Napping (PLAY), everything is written at once. In the browser there is no dip, and your place is written within 30 seconds. Each save goes to a second copy, and the first is left alone until the new one is whole.

## Changing the format

Don't, for a small reason: the creation has no spare byte. If it must change: a new `SAVE_VERSION`, the old one still read, a fixture of the old one under `tests/fixtures/` that is never edited, and a line in the release notes. `SAVE_VIBES` goes up with every new place.

## A box that can't be read is not an empty one

| How the boxes were found | On the FM-1 | To a computer: "Saved boxes" | Backup |
| --- | --- | --- | --- |
| Good | As before | all read | Complete, and says so |
| None in flash, and none ever packed as far as it knows | Sixteen empty | none found | What there is, and that it can't tell if there were any |
| Some can't be read | Crossed out. A tap leaves it alone, a held key packs over it, HOME brings its bytes back | some can't be read, and how many | **Page: no zip.** The good ones one by one, and "Save its bytes". **Recorder:** the good ones, "NOT A COMPLETE BACKUP", exit 1 |
| From a later Zoomies | All crossed out, all locked | from a later Zoomies | As above, with none of them |
| None can be read, and it remembers that some were packed | All crossed out. A held key begins sixteen new ones | can't be read | As above, with none of them |
| 1.7.1-beta1 or older | | doesn't say | What there is, and that a box it can't read would look empty |

- **Nothing is mended, erased or written by itself.** The bytes of an unread box are written back as they were found whenever another box is packed.
- **A computer can't write over what can't be read, or delete it.** That takes a key, held.
- **An unread box's bytes only leave when asked for:** "Save its bytes" on the page, `backup --unread` in the recorder. They may hold somebody's music, so they are never put in a zip or a bundle quietly.
- **Busy, unplugged, or a read that fails:** an error and no zip or folder. Everything is read before anything is written.

`tests/boxes_test.py` makes thirteen kinds of flash and looks at the bytes before and after. `tests/share_test.mjs` runs the site's code on them, `tests/play_test.mjs` the page, and `tests/save_test.c` the format.

### What fits with what

- **The format is version 5, unchanged.** No new flash writes, no new erases, and saves come when they came before.
- **Any older page or recorder** sees an unread box as a file that can only be read, 239 bytes, `box-05.unread`.
- **Any older firmware** with this page or recorder works as before, and they say what they can't know.
- Two numbers were added to the companion's list (7 and 8). None was changed.
- **Going back** to 1.7.1-beta1 or older with an unread box: that version will call it empty again, and lose it when a box is packed.

### What still can't be told

fm1-base's `plat_store_load` gives one answer for "nothing there" and "nothing whole there". It also doesn't say when it took the older of its two copies. So:

1. **All the boxes damaged, and no memory of packing any** (they came from a computer, or the pets' own save is gone too): it says "none found".
2. **The newest copy damaged, the one before it whole:** it opens the older one and says "all read". What was packed last is missing, without a word.
3. A box is read as nonsense only if its numbers are out of range. The checksum is for all sixteen together, so damage inside one box in real flash would most likely show as "none can be read".

**The one thing missing** is a load that says which it was: absent, damaged, or the older copy. That belongs in fm1-base. Until it's there, neither the page nor the recorder says more than the table does.

A backup is still read box by box. The recorder looks at the list again at the end and says if it changed.
