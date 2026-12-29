# Tonight, on the FM-1

The first time Zoomies meets a real one. Parts 1 to 4 need you, one FM-1, a computer and headphones: about an hour, plus the hour it plays by itself.
Stop wherever you like: the order is by what matters most.

**Everything here is unticked because nobody has done it.** Nothing in the simulator counts.

| | |
| --- | --- |
| Date | |
| Commit the build came from | |
| Package, and its SHA-256 | |
| What the Play page says when you connect | |
| What was on the FM-1 before | |
| Memory chip, if you find out (856014 or B36014) | |
| Power: battery, or USB from what | |

## 1. Before anything: the way back

**Don't go on until all four are ticked.**

- [ ] I have SHRUB's own installer or package, for the version that is on it now, and I know where it is
- [ ] I have saved my sounds from SHRUB with whatever SHRUB offers for that, and **looked inside the file**. If it offers nothing, I have written down
      what I'd miss, and decided I can live without it
- [ ] I have M-VAVE's firmware too, from [their page](https://www.m-vave.com/download), as the second way back
- [ ] The battery is well charged, and the cable goes straight into the computer

A whole copy of the memory is possible as well, but it is a poor net: the tool that makes one can only write M-VAVE's own firmware back, not SHRUB. It's
under [Advanced](#advanced-another-evening).

## 2. Get the build, and put it on

There is no FM-1 package with this work in it yet. GitHub makes one for every push:

1. Commit and push. Wait for "Test and build" to go green, all of it.
2. Download it, and write its fingerprint in the table above:

```bash
gh run download --name zoomies-fm1-test-build --dir app/build/fm1
```

```bash
shasum -a 256 app/build/fm1/zoomies.fwsc
```

`gh run download` asks which run. Choose the one for the commit you just pushed.

3. Make a copy of the site with the installer in it, on this computer only:

```bash
python3 site/build.py --out app/build/site-fm1 --package app/build/fm1/zoomies.fwsc --version 1.0-test
```

```bash
python3 -m http.server 8482 --bind 127.0.0.1 -d app/build/site-fm1
```

4. In Chrome or Edge, open <http://127.0.0.1:8482/installer/>. Press Install, allow MIDI, and **leave the cable and the power alone until it says Done.**

- [ ] It installed, and it says Zoomies is on there
- [ ] It restarted into the room, and they were playing
- [ ] It does the same after switching off and on

If the install stops half way: plug back in, press Install again. If it won't start at all: [INSTALL.md](INSTALL.md#if-something-goes-wrong).

## 3. The things only this can tell us

### Saving makes a gap. Is it bearable?

**This is the big question.** Writing to the FM-1's memory stops everything on the chip for a moment, the sound too, so Zoomies hushes itself around a save. The
simulator can't show how that sounds.

| Do this | Listen for | What I heard |
| --- | --- | --- |
| Turn a knob, then let it play and leave it alone for a minute | One short gap, a few seconds to half a minute after. Then none until you touch something | |
| Keep turning knobs for three minutes | A gap at most every 30 seconds | |
| Pack a box in the middle of a phrase | A gap right as you pack | |
| The same three, in headphones | A click or a thump is worse than silence. Which is it? | |

- [ ] I could play a friend's party with it
- [ ] I'd notice, but fine
- [ ] No. It has to change before anyone else gets it

### Does it keep up?

There is no load meter in Zoomies, so your ears are the meter. Crackle, stutter or a slow screen means it can't.

- [ ] ALGORITHM all the way up, every knob on SPACE all the way up, all four awake, REC for the drop, then hold black keys 6 to 10 one after another. Do it in
      LASER POINTER, the fastest, and in whichever vibe sounds fullest
- [ ] An hour like that, by itself, with no dropout and no restart. Worst thing heard, and when: ______
- [ ] The screen kept moving with the music

### Is it loud in the wrong places?

Start with MASTER low. Speaker first, then headphones **on the table**, then on your ears.

- [ ] MASTER goes from silent to loud, smoothly
- [ ] The drop isn't a shock in headphones
- [ ] The bass is there on headphones, and doesn't rattle the speaker
- [ ] Nothing hisses, hums or whines when they nap

## 4. Does it work like it says?

- [ ] The four knobs do what's above them on the screen, left to right
- [ ] Every knob goes up when turned right: SELECT, PRESETS and ALGORITHM too
- [ ] All 16 white keys, all 11 black keys, and every button do what [MANUAL.md](MANUAL.md#every-control) says
- [ ] Hold GLO and touch things: the right cat answers, nothing changes, and tapping GLO goes back
- [ ] The words can be read at arm's length
- [ ] Shape something, catch it, pack it. Switch off for ten seconds, and on. The box is there, and it opens as it was
- [ ] SURPRISE, then hold HOME: back to what it was
- [ ] Battery alone, USB power alone, and pulling USB out while it plays on battery

Files, over USB. Use the Play page (`http://127.0.0.1:8482/play/`, "An FM-1's, on USB"):

- [ ] Connect. It says which version
- [ ] Save what's playing to the computer. Change things. Open the file, "Play it now": it's back
- [ ] Put one of our four in an empty box, then replace it with another. It asks first both times, and the box really has it after switching off and on
- [ ] Save every box, in one zip
- [ ] Pull the cable out **while nothing is being sent**. The page says so. Plug in, Connect: it carries on

The very last part, the way back:

- [ ] SHRUB is on it again, starts, and has my sounds. Or: I left Zoomies on it, and I'm fine with that

## 5. If you have the gear

| Needs | Try | What happened |
| --- | --- | --- |
| Something that sends MIDI clock into the jack | Start, stop, a tempo change, pulling the lead. It follows, and keeps the last tempo when the clock goes | |
| Music software on the computer | Notes come in on channels 1 to 4. PLAY: every note ends. Pull the cable while it plays, plug in again: nothing hangs, nothing is late | |
| Clock from the software | It follows. Two clocks at once: the first one leads | |
| An FM-1 with the other memory chip | Parts 2 to 4 again. **Until then, only one of the two is tested, whatever the package says** | |
| Someone who has never seen it | Hand it over and say nothing for five minutes. What did they try first? | |

## Advanced, another evening

These can leave an FM-1 that doesn't start. Only with all of this true:

- [ ] Everything above is done
- [ ] Both ways back have been used once, not only downloaded
- [ ] I've read all of [felucca-bsp's rescue notes](../base/bsp/tools/fm1_rescue.py), and can get it into the chip's update mode with REC held while switching on
- [ ] `fm1_rescue.py` has made its backup of the whole memory once. Without `--write` it only reads. It needs `sudo`, a terminal, and downloads a small
      loader from somebody else's GitHub, checked against a fingerprint
- [ ] I'm ready for this one to stay broken for a while

Then:

- [ ] Power gone during a box save, ten times. Afterwards the boxes are the old ones or the new ones, never a mix
- [ ] An update cut off half way, then plugged in and installed again
- [ ] M-VAVE's firmware put back by the installer page, then Zoomies again

## How did it go?

| | |
| --- | --- |
| Good enough for a few testers? | |
| What must change first | |
| What I'd tell Claude | |

If it crashed: leave it on, open the installer page, and press "Read the crash report" at the bottom. Copy the lot.

Then [PUBLISHING.md](PUBLISHING.md) has the go or no-go list.
