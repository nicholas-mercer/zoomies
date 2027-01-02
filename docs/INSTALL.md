# Installing Zoomies on an FM-1

<!-- no installer -->
**The newest is [v1.13.0-beta1](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.13.0-beta1).** [Install it from the website](https://ifitfitsitsits.cc/install/).
<!-- /no installer -->

Here's how it works, what to back up, and how to get back to the firmware you have now.

## What you need

- **An M-VAVE FM-1.** There are two memory chips around, 856014 and B36014. The build is made for both. It has been played on 856014; [B36014 hasn't been verified yet](SUPPORT.md#on-an-fm-1).
- **Chrome or Edge on a computer.** The installer uses MIDI to talk to the FM-1, and not every browser supports that.
- **A USB cable that carries data,** plugged straight into the computer rather than a hub.
- **A charged battery** and about ten minutes when you won't need to unplug anything.

## Before you install: keep what you have

Installing replaces the firmware on your FM-1. It can also overwrite sounds and songs saved by the old one, and going back later won't restore them. So first:

1. **Get a copy of your current firmware.** M-VAVE's own is on [their download page](https://www.m-vave.com/download). For anything else, get the installer
   or package from whoever makes it.
2. **Back up your sounds and songs** using that firmware's own tool, if it has one. Open the backup and check your work is really in there.
3. **Updating Zoomies?** Save the FM-1's boxes first. On the Play page, under "Working with", choose **An FM-1 over USB** and press Connect. Then open **The sixteen boxes**, press "Save every box", and check that it says "on your FM-1". Count the files against the boxes on your SAVE screen.
   Without that step you'd be saving the boxes in your browser. [Backing up and putting back](MANUAL.md#back-up-your-boxes).

> **You need both kinds of backup.** A zip of your boxes holds your creations, but can't bring back a firmware. A firmware package does the opposite.

## Install

1. Plug the FM-1 into your computer and switch it on. You don't need a special mode.
2. Close anything else that might be using it, including other browser tabs.
3. Open the installer and press Install. Allow MIDI when the browser asks.
4. The FM-1 will show UPDATING and a progress bar, or its screen will go dark. This can take several minutes. **Don't unplug it or switch it off until the page
   says Done.**
5. It restarts, and the band's already playing.

The installer then checks which version is on the FM-1 and tells you if it isn't the one it just wrote.

You'll also see an offer to install m-bootloader, a separate recovery menu by Julius Vitkauskas. It replaces M-VAVE's bootloader. Zoomies doesn't need it.

## Update

[Save the FM-1's boxes](MANUAL.md#back-up-your-boxes) to your computer, then install the new version the same way.

**From 1.4.0-beta1 or newer, your boxes should still be there, and open.** A box keeps the notes and where every knob was, and an update doesn't change those. It doesn't keep the sound itself. Some updates improve
a place's voices or what a knob does, and then a tune you kept can sound a little different. [The release notes](RELEASE-NOTES.md) say where.

**From 1.3.0-beta1 or older, it empties the sixteen boxes, once.** The pets make music another way now, and it can't open those tunes. How well the pets know you stays. A copy
of them is a keepsake: the Play page can't open those files or put them back, even into the older version.

**Going back to an older version?** Save your boxes first. What matters is how each version keeps creations, not its number. Every release since 1.4.0-beta1 has kept them the same way, so those should open each other's boxes.
An older one that doesn't know the newer way, such as 1.3.0-beta1, can't open them and won't write over them either. **So it plays, but can't save your place or any box** until you update again.
And if a box is crossed out, don't go back to 1.7.1-beta1 or older: those call it empty, and lose it when you pack another. [What a save holds, and who opens what](contracts/saves.md#who-opens-what).

## Go back

Save your boxes first, because another firmware may overwrite them.

- **To M-VAVE's firmware:** download it from [M-VAVE](https://www.m-vave.com/download), then choose that file under "Back to the stock firmware" on the installer page.
  The page checks it's really theirs before writing. M-VAVE's own updater, M-UPGRADE, works too.
- **To any other firmware:** use its own installer. If that doesn't find your FM-1, put M-VAVE's on first and go on from there. SHRUB's installer, for one, asks for that.

## If something goes wrong

- **It stopped partway.** The FM-1 stays in update mode until it's finished. Plug it back in and press Install again.
- **The page can't find the FM-1.** Try another cable first. Then close any other program or tab that might be using it.
- **It installed but won't start.** Switch it off and on again. If it still won't start, switch it on with REC held. That's the chip's own update mode, and a Mac or Linux
  computer can restore M-VAVE's firmware through it. (Don't hold OCT- and OCT+ instead, as you would on some other firmware. In Zoomies that opens the panel's calibration.) You'll need to be comfortable with a terminal: [recovering an FM-1 that won't start](https://github.com/hugelton/felucca-bsp/tree/main/tools). It saves
  a copy of the whole memory before it writes anything.
- **Something else?** [Help, and what to know](SUPPORT.md).
- **It crashed while playing.** Leave it switched on, connect it, and press "Read the crash report" at the bottom of the installer page.
