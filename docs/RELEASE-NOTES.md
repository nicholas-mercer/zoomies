# Zoomies 1.5.0-beta1

> The text for the [release page](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.5.0-beta1), below this box. Published 30 December 2026.
> What 1.4.0-beta1 said is on [its own page](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.4.0-beta1).

**This is a beta, hours old.** The same code, as a test build, has been played on one FM-1: BIG ROOM, BLACK FUR and RUST CLAWS, with both cores working and no note dropped. The hardest it worked was 79%. Five blocks of sound came too late in that session, two, two and one, and we don't know why yet: you may hear a tick. **The other six places haven't been measured,** and 3 AM is the one that asks the most. A long session and the newer memory chip haven't been tried either. Please install this only if you've changed firmware before and have your way back downloaded.

**Your boxes from 1.4.0-beta1 should stay,** and open with their own notes and knobs. They will sound different, SUNBEAM's most of all. Save every box to your computer first anyway: nobody has checked this on an FM-1 yet.

**From 1.3.0-beta1 or older, it empties your sixteen boxes, once.** Those tunes can't be played by the way the pets make music now. How well the pets know you stays. And going back to one of those doesn't work well: it plays, but **it can't keep your place or your boxes** until you install a newer one again.

## New since 1.4.0-beta1

**The same music, with a better voice.** Nothing about what the pets play has changed, and there is no new page or knob.

- **Strings.** Pancake plucks in SUNBEAM, TOY BOX and UNDER THE SOFA, Zed in BIG ROOM, RUST CLAWS and RAINY WINDOW, and G plucks his bass in SUNBEAM
- **A throat,** a voice that says the same vowel on every note: Pancake in BLACK FUR and 3 AM, Zed in LASER POINTER and UNDER THE SOFA
- **GROWL is cleaner,** most of all on low and middle notes. It should still growl
- **FUZZY** does something in its left half too, in every place
- **SHAPE** near 80 no longer thins the note out
- **Slow, soft starts** keep their loudness
- **Harder is brighter,** not only louder

Three cats and a dog who play music together, and let you interfere.

Switch it on and they're already playing. Throw yarn on the white keys. Turn ALGORITHM and it gets silly. Press SEQ when it's good, and pack it in a box.
You can't play a wrong note, and holding HOME takes back the last thing that went wrong.

## What's in it

- **Eight vibes,** from a rainy window to a laser pointer
- **Four knobs that always make sense,** and eight more pages when you want to dig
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

- **There is a short dip in the sound when it saves,** once a minute at the most while you're changing things, and when you pack a box. The FM-1 can't do both at once.
- **Undo is one step.** It covers surprises, vibes, boxes and files. It doesn't cover turning a knob: turn it back.
- **A creation starts from the top,** not from the beat where you saved it. Caught, everybody's pattern stays as it is. Not caught, it starts the same and then wanders.
- **On MIDI, a channel is a player:** in UNDER THE SOFA the tune is G's, on channel 3. Slides and growls aren't sent.
- **How well they know you stays on your FM-1.** It isn't in the files.
- **Another box's clock:** start, stop and tempo are followed. "Continue from bar 17" isn't.
- **No Bluetooth.** M-VAVE's chip maker's code for it can't be mixed with ours, for licence reasons.
- **In a browser, clearing the site's data clears your boxes.** Save the ones you love.

## The files

- **`zoomies-1.5.0-beta1.fwsc`** is the one for an FM-1. The installer page gets it for you.
- `zoomies-1.5.0-beta1.rfm1` is for the RemoteFM1 app. It is **not** for an FM-1.
- `zoomies-1.5.0-beta1-app.bin` and `firmware.json` are for tools. `SHA256SUMS` has every file's checksum, and GitHub signed them all as built from this source.

## Something wrong? Something missing?

[Tell us](https://github.com/nicholas-mercer/zoomies/issues/new/choose). Or go back: [the way out](https://ifitfitsitsits.cc/install/#go-back) is the same few minutes.

## Thanks

Charles Vestal for fm1-base and Leo Kuroshita for felucca-bsp, without which none of this would run. G, Pancake, Zed and Mr. Pickles,
who were no help at all.
