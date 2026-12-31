# A box that can't be read is not an empty one

**In 1.7.2-beta1.** Branch `feat/box-integrity`, from `main` at `2c6a660` (1.7.1-beta1), 31 December 2026. All of it was tried in the simulator, on flash made up for it. **No real damaged box was ever seen.** The owner reported it "working on device" before the release, without details.

## What went wrong

Each was made to happen on `2c6a660` first.

| What was in flash | What 1.7.1-beta1 did |
| --- | --- |
| One box that can't be read, the rest good | Showed it as empty, and offered it to a computer as empty and free to write. A backup left it out and called itself done. **Packing any other box erased it** |
| All the boxes damaged or cut short | Showed sixteen empty boxes. **The next one packed was written over them** |
| Boxes from a later Zoomies | Left alone, rightly. But the recorder's backup ended as a success with none of them in it |

## What it does now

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

## What fits with what

- **The format is version 5, unchanged.** No new flash writes, no new erases, and saves come when they came before.
- **Any older page or recorder** sees an unread box as a file that can only be read, 239 bytes, `box-05.unread`.
- **Any older firmware** with this page or recorder works as before, and they say what they can't know.
- Two numbers were added to the companion's list (7 and 8). None was changed.
- **Going back** to 1.7.1-beta1 with an unread box: that version will call it empty again, and lose it when a box is packed.

## What still can't be told

fm1-base's `plat_store_load` gives one answer for "nothing there" and "nothing whole there". It also doesn't say when it took the older of its two copies. So:

1. **All the boxes damaged, and no memory of packing any** (they came from a computer, or the pets' own save is gone too): it says "none found".
2. **The newest copy damaged, the one before it whole:** it opens the older one and says "all read". What was packed last is missing, without a word.
3. A box is read as nonsense only if its numbers are out of range. The checksum is for all sixteen together, so damage inside one box in real flash would most likely show as "none can be read".

**The one thing missing** is a load that says which it was: absent, damaged, or the older copy. That belongs in fm1-base. Until it's there, neither the page nor the recorder says more than the table does.

Saves from 1.3.0-beta1 and older are still [emptied once](../implementation/COMPATIBILITY.md#what-came-before-is-let-go-of-once), as announced.
A backup is still read box by box. The recorder looks at the list again at the end and says if it changed.
