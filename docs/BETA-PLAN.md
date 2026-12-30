# Finding people to try it

Nobody has been contacted, and nothing here has been posted. Two invitations: one that can go out now, and one that waits for the FM-1.

| | Browser | FM-1 |
| --- | --- | --- |
| When | Once the current website is live | After [the hardware test](HARDWARE-TEST-TONIGHT.md), stages 0 to 5, the way home included |
| Who | Anyone | People who have changed firmware before, have their own backup, and can live without the FM-1 for a week |
| What it could cost them | Ten minutes | Their sounds, and possibly the FM-1 |

## The first group

Eight to twelve people. Enough to see the same problem twice, few enough to answer everyone.

| How many | Who | What only they can tell us |
| --- | --- | --- |
| 3 or 4 | Never used a synth | Whether the first minute works, and what "Catch" means to them |
| 2 or 3 | Know their way round one | Whether it's a toy they'd come back to |
| 1 or 2 | Use a screen reader | Whether the words are enough to play by. **Pay them if you can:** the group below recommends it, and this is work |
| 2, later | Own an FM-1 with the 856014 chip | |
| 2, later | Own one with the B36014 chip | Whether saves survive switching off. **We need both before a release says "both"** |

An owner can see which chip they have in M-Flasher (press Download Mode, then Device Info, Flash Chip; say no to its bootloader). `fm1_install.py --info` says it too, if the firmware on there does: Zoomies doesn't. M-VAVE's forum has [their note on the two](https://forum.m-vave.com/topic/89).

## Where

Read on 29 December 2026. Look at the rules again before you post: they change, and some couldn't be read.

| Place | Why | Rules, as read | Browser now | FM-1 later |
| --- | --- | --- | --- | --- |
| [Elektronauts, "M-vave fm-1"](https://www.elektronauts.com/t/m-vave-fm-1/252170) | Busy, and makers post free firmware there | [No spam](https://www.elektronauts.com/guidelines). Nothing found about your own projects | **Start here.** One post, in that thread | Yes |
| [M-VAVE's forum](https://forum.m-vave.com/) | The maker's own. Other people's firmware is welcome | [Say it's third-party](https://forum.m-vave.com/topic/2), which device, version, source, how to install, what's known to be wrong | Perhaps, as a discussion | Yes, with all of that filled in |
| [Sound Without Sight, user testing](https://soundwithoutsight.org/community/user-testing/) | Blind and partially sighted musicians who test things | A private, moderated group. For things that are out or announced | Yes, for the screen reader | No |
| [fm1-emu, Discussions](https://github.com/joakimeriksson/fm1-emu/discussions) | People who like FM-1s in browsers | None found | Perhaps, if it's about the browser side | No |
| [fm1-custom-fw](https://github.com/aroum/fm1-custom-fw) | The best-known list of FM-1 firmware | None written. Pull requests add entries | No | Yes, with a public source |
| [The Firmware Hub](https://thefirmwarehub.com/submit/) | Where owners look | **Won't list anything untested.** Public source, a release, an `fmhub.json`, and a person checks each one | No | Yes, last |
| [r/MVaveFM1](https://www.reddit.com/r/MVaveFM1/) | Announcements get posted there | **Couldn't be read.** Look at the sidebar | Ask first | Ask first |

Not for this: the issue trackers of fm1-base or felucca-bsp, which are for their own work, and lines, whose [guidelines](https://llllllll.co/guidelines) don't want people dropping in for product research.
There's also an FM-1 Discord whose invitations had run out, so its rules are unknown.

One place at a time, a few days apart. Stay and answer. If nobody replies, that's an answer too, and posting again isn't the fix.

## Two posts, to edit

### Come play with the browser version

> **Three cats and a dog have a synth now, and it runs in your browser**
>
> I made a small generative synth called Zoomies. The pets make up the tune, you meddle: turn a knob, throw yarn at the keys, wake the dog, and catch a loop when it gets good. You can't play a wrong note.
>
> It's free, there's no account, and it's silent until you switch it on: https://ifitfitsitsits.cc/play/
>
> It's firmware for the M-VAVE FM-1 as well. The second beta is out, for people who've changed firmware before: https://ifitfitsitsits.cc/install/
>
> If you give it ten minutes, I'd love to know one thing: where did you get lost? Which browser helps too. Zed has opinions, but she won't share them.

(Say where to answer: the thread itself is fine. Add the source link only when it opens for someone who isn't you.)

### Help test the FM-1 beta

**Not yet. Every [bracket] needs a true answer from the hardware test first. If one can't be filled in, don't post.**

> **Zoomies on the FM-1: looking for a few careful testers**
>
> Zoomies is a generative synth run by three cats and a dog. It's free third-party firmware for the M-VAVE FM-1, not from M-VAVE. You can hear it first in your browser: https://ifitfitsitsits.cc/play/
>
> It's a beta. So far it has run on [how many] FM-1, with the 856014 chip, for [how long]. Going back to [which firmware] worked [how many times]. **The other chip, B36014, is [untested / tested by whom].**
>
> Known: the sound dips for a moment when it saves, about once a minute at most while you're changing things. [Anything else.]
>
> It replaces what's on your FM-1 and may write over your sounds. Please only join if you've changed firmware before, have a backup you've opened, and have your way back downloaded.
>
> Version, checksum, how to install and how to get back: [release link]. Source: [link, checked signed out].
>
> It would help to know which chip yours has, and whether a box is still there after switching off.

## Ten to fifteen minutes, for anyone

Send this as it is. Don't explain more: where they get stuck is what we want to know.

1. Open https://ifitfitsitsits.cc/play/ and switch it on. Do whatever you like for two minutes.
2. Find out what a button does **without leaving the instrument**.
3. Change the sound until you like it, then pick another vibe.
4. Throw some yarn.
5. When something's good, make it stay.
6. Put it in a box. Change everything. Get it back.
7. Save it to your computer, and open that file again.

Then, in as many words as you like:

- Where did you get lost, or have to guess?
- What did you try first?
- Did anything stop, crackle, or disappear?
- Which browser, and computer or phone? On an FM-1: the version the Play page shows, the chip, and what it's plugged into.

No form and no account. If they send a creation, a `.zoomies` file has the sound in it and nothing about them.

## What to do with what they say

1. **First: anything lost, anything that won't start or go back, sound that stops.** Today. If it's an FM-1, ask everyone else to wait until you know.
2. **Then: anything two people got lost at.** Usually words before code.
3. **Then: ideas.** Write them down, say thanks, promise nothing.

One line each: what happened, to whom (a beginner, an owner), how to make it happen again, how bad.

**Keep people out of it.** No names, addresses, or messages copied into a public issue: say it again in your own words. Ask before you quote anyone, use their recording, or put their creation on the
site, say where it will be used, and keep their yes.

## The list

What we have evidence for, worst first. Nothing gets on it for being a nice idea.

| | Seen | Who it touches | How bad | How to see it | Next |
| --- | --- | --- | --- | --- | --- |
| 1 | Tried on one FM-1 only, and not all of the test is done | Every owner | Stops a release | | The rest of [the hardware test](HARDWARE-TEST-TONIGHT.md), then a second FM-1 |
| 2 | Saving stops the sound for a moment, by the way the chip works. It was a clear gap; since `3dcc0c7` it's rarer and fades: "way softer now" | Every owner, while playing | Small, to one pair of ears | Turn a knob, wait ten seconds | See what testers say |
| 3 | FM-1 firmware elsewhere lost its saves at power-off on the newer chip. Our base knows both, on paper | Owners of newer ones | Lost work, if so | Pack a box, off, on | Stage 3, then somebody with the other chip |
| 4 | OCT− and OCT+ at power-on is recovery on SHRUB, and panel calibration on Zoomies. It comes from fm1-base | Anyone coming from SHRUB, on a bad day | Confusing at the worst moment | Read both guides | Now in the install guide. Ask fm1-base what they think, once it has been seen on a real one |
| 5 | On a phone the panel is wider than the screen, and slides | Anyone who opens the link on a phone, which will be most | Unknown | Open Play on a phone | Watch two people do it before changing anything |
| 6 | The Play page fetches 259 KB of instrument (79 KB on the wire) before anyone switches on | Slow connections | Small: it also makes switching on quick | `node tools/measure_site.mjs --page /play/` | Leave it, unless someone waits |
| 7 | Two betas have been through the tag and the draft. The website's installer offers 1.2.4-beta1, and nobody has said yet that they used it | Us | Stops installs from the website | [PUBLISHING.md](PUBLISHING.md) | Tag and draft worked both times. The website's installer still has to be tried on a real FM-1 |
| 8 | The Firmware Hub wants an `fmhub.json` | Us, later | Small | [Their rules](https://thefirmwarehub.com/submit/) | After 1 to 3 |
