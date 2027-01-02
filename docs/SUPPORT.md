# Help, and what to know

Zoomies is a beta. It has been installed, played and listened to on a real FM-1 all through its making, and it runs in a browser for anyone. This page is the one place for what we know doesn't work yet, what hasn't been checked, and how to get help.

## Getting help

[Open an issue](https://github.com/nicholas-mercer/zoomies/issues/new/choose). There's a short form for a problem and one for an idea. Say which version (the Play page shows it, and so does the FM-1 when you connect it there) and whether it was an FM-1 or a browser. "I got lost here" is as welcome as a bug.

## If you think you've lost something

- **Leave it switched on.** What you're hearing stays as long as Zoomies is on.
- **Copy the FM-1's boxes to your computer.** Copying changes nothing on it. On the Play page, under "Working with", choose **An FM-1 over USB** and press **Connect**. Then open **The sixteen boxes** and press **Save every box**.
- **Check whose boxes you got.** The page should say "on your FM-1". If it says "in this browser", those are the browser's own boxes: choose the FM-1 and press it again. (If it's the browser's you want, leave **Zoomies on this page** chosen.)
- **A crossed-out box isn't empty.** Zoomies can't read it, and leaves it alone until you hold its key. While there is one, the page makes no zip, but you can save the good boxes one by one. [What to do first](MANUAL.md#if-a-box-is-unreadable).
- If all sixteen are crossed out, don't hold a key on the SAVE page until you've asked: that begins sixteen new boxes.

## On an FM-1

- **Checked on one kind of FM-1.** Ours has the older memory chip (856014). Newer FM-1s have another (B36014). Zoomies is built to accept both, but it hasn't been verified on B36014: if you have one, the thing to tell us is whether a packed box is still there after switching off and on.
- **A short dip in the sound when it saves.** Writing to the FM-1's memory stops the sound for a moment. So while you play, your place is saved at most every five minutes, and a box the moment you pack it. **Press PLAY before you switch off,** and give it a few seconds: that saves where you are. Otherwise the last few minutes of knob turns and tune can be gone, more if you've only been listening.
- **Installing needs Chrome or Edge on a computer.** The installer talks to the FM-1 over Web MIDI, which other browsers don't have.
- **Recovery is REC held while you switch on.** Not OCT− and OCT+, as on some other firmware: in Zoomies those open the panel's calibration.
- **Not every way in and out has been walked.** Installing over M-VAVE's own firmware and updating from an earlier Zoomies are the paths we've used. Going back from Zoomies to M-VAVE's, and coming from or going to other custom firmware, haven't been checked one by one. [Installing](INSTALL.md) says how to keep your way back.
- **Going back to an older Zoomies** depends on how each one keeps creations, not on the number. Every release since 1.4.0-beta1 has kept them the same way, so they should open each other's boxes, though not always with quite the same sound. One that doesn't know the newer way can't open them, and can't save its own until you update again. [Before you go back](INSTALL.md#update).
- **Coming from 1.3.0-beta1 or older, the sixteen boxes are emptied, once.** The band makes music another way now and can't play those tunes.
- **No Bluetooth.** The chip maker's Bluetooth library can't be combined with GPL code.
- **The screen reader's words** are sent by the firmware for fm1-reader. Nobody has yet used Zoomies with it day to day and told us how it goes.

## In a browser

- **Needs a current browser.** It's tested in Chrome on a computer, and played on a phone. Safari and Firefox get less attention: tell us what breaks.
- **What the browser keeps can go away.** Boxes in the browser belong to one browser on one device. Clearing the site's data erases them, a private window forgets them, and Safari can erase them by itself after about a week away. A file on your computer is the only copy none of this touches.
- **The browser version is often newer than the FM-1's.** A creation made here may be refused by an FM-1 with an older Zoomies. It says so and changes nothing. Update the FM-1.
- **Big controls** are an optional second view of the Play page. They haven't been tried with a screen reader.
- **Keep the sound** records the Zoomies in the browser, never an FM-1, and needs about 45 MB of memory while it's on.

## Backups

- A backup is a zip of one small file for each box. It's read box by box, so don't pack boxes on the FM-1 while it's being made.
- Putting it back is one file at a time. There's no button for a whole zip.
- If the newest copy of the boxes in the FM-1's memory is damaged and the one before it is whole, Zoomies opens the older one without saying so. What was packed last is then missing.

## With other gear

- **Notes and a clock go out over USB only.** The FM-1's MIDI jack is an input. No bends, no knobs.
- It follows a clock, and takes notes, over USB or the jack.
- Tested mostly with the instrument's own code and made-up MIDI ports. Real synths and DAWs have had little time: [what was tried](OTHER-INSTRUMENTS.md#five-ways-to-use-it).
- If the USB cable comes out while a note sounds, the other end never hears it end. Press the panic button on that synth.

## Small things

- **TOY BOX** is no longer on the shelf, but creations kept there still open. On a single loudspeaker that adds left and right, its chords disappear.
- After 250 days of playing without a break, the beat slips once.
