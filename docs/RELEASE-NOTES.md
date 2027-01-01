# Zoomies 1.10.0-beta1

> The text for the [release page](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.10.0-beta1), below this box. Published 1 January 2027.
> What 1.9.0-beta1 said is on [its own page](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.9.0-beta1).

**This is a beta, and no FM-1 has run it yet. Nobody has listened to its new sounds either:** they were made from measurements and from what each place is meant to be, and went out on the owner's word. Its tests pass in the simulator. If something sounds worse than it did, [please say so](https://github.com/nicholas-mercer/zoomies/issues), and 1.9.0-beta1 is still there to go back to. If it breaks up on an FM-1, UNDER THE SOFA and 3 AM with everything turned up are the likeliest.

**Your boxes from 1.4.0-beta1 or newer should stay.** They are saved the same way. Save every box to your computer first anyway: [how](https://github.com/nicholas-mercer/zoomies/blob/main/docs/MANUAL.md#back-up-your-boxes).

**From 1.3.0-beta1 or older, it empties your sixteen boxes, once.** Those tunes can't be played by the way the pets make music now. How well the pets know you stays. And going back to one of those doesn't work well: it plays, but **it can't keep your place or your boxes** until you install a newer one again.

## New since 1.9.0-beta1

**Three places sound more like themselves.** Same notes, same knobs:

- **BIG ROOM, SMALL CAT:** the chords open when struck and close again, and sit wider
- **3 AM:** the one making something comes forward, and the chords under her are shorter. Turn METAL up and her key is hollow
- **UNDER THE SOFA:** G's notes have a beginning, as if plucked, and what answers him is smaller than he is

> **Something you kept in one of those three sounds different.** The notes are the same. The other places, RAINY WINDOW and TOY BOX among them, are untouched.

**Two more for PAWS ON, in time.** Press FX on the PAWS ON page, and the white keys on the right are new:

- **CHOP,** keys 9 to 12: the tune and the chords are cut to pieces on the beat, faster to the right. The echoes ring on, and the low end is never cut
- **SNAG,** keys 13 to 16: what was just played is caught and goes round while you hold. A beat, a half, a quarter, an eighth. G plays on under it

BLOOM and PUMP are where they were when it isn't in time: press FX again. CHOP and SNAG move no knob, and nothing of them is in a box or a file.

**Just the sound, on the website.** [Play](https://ifitfitsitsits.cc/play/) can save the sound of what's playing as a small file, and put it on another creation in the same place without touching its tune. It says first what will change, and HOME takes it back.

The music, the saves and MIDI are 1.9.0-beta1's.

**Coming from 1.8.2-beta1 or older?** [What 1.9.0-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.9.0-beta1): the WIGGLE and TOUCH pages come alive, and the other places sound a little different from the start too.

**Coming from 1.8.1-beta1 or older?** It saves less often while it plays now, every five minutes at most. **Press PLAY and wait a few seconds before you switch off,** or up to five minutes of knobs and tune can be gone. Boxes save the moment you pack them. [What else 1.8.2-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.2-beta1).

**Coming from 1.7.2-beta1 or older?** [What 1.8.0-beta1 brought](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.8.0-beta1): press FX on the PAWS ON page, and the white keys bend the sound in time with the music.

[How to play](https://github.com/nicholas-mercer/zoomies/blob/main/docs/MANUAL.md) has all of it.

Three cats and a dog who play music together, and let you interfere.

Switch it on and they're already playing. Throw yarn on the white keys. Turn ALGORITHM and it gets silly. Press SEQ when it's good, and pack it in a box.
You can't play a wrong note, and holding HOME takes back the last thing that went wrong.

## What's in it

- **Eight vibes,** from a rainy window to a laser pointer
- **Four knobs that always make sense,** and more pages when you want to dig
- **Sixteen boxes,** and your place is remembered when you switch off
- **A song that arranges itself,** or everyone at once if you'd rather
- **Mr. Pickles,** who sleeps through most of it, and then doesn't
- **Ask a cat:** hold GLO, touch anything, and somebody explains it. Nothing changes while you ask
- **Files you can share:** what you make is a tiny file. It opens in a browser, or on another FM-1
- **It plays with others:** clock and notes in, at the jack or over USB. Notes and clock out, over USB
- **A household that gets to know you.** Nothing is locked behind it

## Before you install

It replaces what is on your FM-1, and may write over what that firmware saved. Keep a copy of both, in that order:
[Installing Zoomies](https://ifitfitsitsits.cc/install/).

## Which FM-1s

The M-VAVE FM-1. There are two memory chips around, 856014 and B36014, and the build is made for both. Everything so far was tried on 856014, the older one, on one FM-1. **B36014: never.** If yours
has that one, please tell us how it goes, and above all whether a box is still there after switching off.

Installing needs Chrome or Edge on a computer. Playing in a browser works in any recent one. Sharing files with an FM-1 needs Chrome or Edge.

## Good to know

- **There is a short dip in the sound when it saves,** every five minutes at the most while you're changing things, and when you pack a box. The FM-1 can't do both at once.
- **Undo is one step,** apart from notes of yours, which come out a handful at a time. It covers surprises, vibes, boxes and files. It doesn't cover turning a knob: turn it back.
- **A creation starts from the top,** not from the beat where you saved it. Caught, everybody's pattern stays as it is. Not caught, it starts the same and then wanders.
- **On MIDI, a channel is a player:** in UNDER THE SOFA the tune is G's, on channel 3. Slides and growls aren't sent.
- **How well they know you stays on your FM-1.** It isn't in the files.
- **Another box's clock:** start, stop and tempo are followed. "Continue from bar 17" isn't.
- **No Bluetooth.** M-VAVE's chip maker's code for it can't be mixed with ours, for licence reasons.
- **In a browser, clearing the site's data clears your boxes.** Save the ones you love.

## The files

- **`zoomies-1.10.0-beta1.fwsc`** is the one for an FM-1. The installer page gets it for you.
- `zoomies-1.10.0-beta1.rfm1` is for the RemoteFM1 app. It is **not** for an FM-1.
- `zoomies-1.10.0-beta1-app.bin` and `firmware.json` are for tools. `SHA256SUMS` has every file's checksum, and GitHub signed them all as built from this source.

## Something wrong? Something missing?

[Tell us](https://github.com/nicholas-mercer/zoomies/issues/new/choose). Or go back: [the way out](https://ifitfitsitsits.cc/install/#go-back) is the same few minutes.

## Thanks

Charles Vestal for fm1-base and Leo Kuroshita for felucca-bsp, without which none of this would run. G, Pancake, Zed and Mr. Pickles,
who were no help at all.
