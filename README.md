<p align="center">
  <a href="https://ifitfitsitsits.cc/"><img src="docs/img/readme/card.png" width="720" alt="Zoomies: Zed in the window with her back turned, G on an amplifier, Pancake peeking out of a cardboard box, and Mr. Pickles asleep on the floor"></a>
</p>

<h3 align="center">Three cats and a dog started a band. You get to meddle.</h3>

<p align="center">
  <a href="https://ifitfitsitsits.cc/play/"><b>Play it in your browser</b></a> &nbsp;·&nbsp;
  <a href="docs/MANUAL.md">How to play</a> &nbsp;·&nbsp;
  <a href="docs/INSTALL.md">Put it on an FM-1</a> &nbsp;·&nbsp;
  <a href="https://github.com/nicholas-mercer/zoomies/issues/new/choose">Tell us something</a>
</p>

<p align="center">
  <a href="https://github.com/nicholas-mercer/zoomies/releases"><img src="https://img.shields.io/github/v/release/nicholas-mercer/zoomies?include_prereleases&amp;label=FM-1&amp;color=48e2ce" alt="The newest FM-1 release"></a>
  <a href="https://github.com/nicholas-mercer/zoomies/actions/workflows/test.yml"><img src="https://github.com/nicholas-mercer/zoomies/actions/workflows/test.yml/badge.svg?branch=main" alt="Whether the tests pass"></a>
  <a href="LICENSE"><img src="https://img.shields.io/badge/licence-GPL--3.0--only-f5c451" alt="Licence: GPL-3.0-only"></a>
</p>

Zoomies is a small generative synthesizer. It makes up the tune, and you shape it: turn a knob, throw some yarn, send somebody to bed, and keep the good bits in a cardboard box.

They're already playing when you switch on. You can't play a wrong note, and you don't need to know any music.

It runs in your browser, with nothing to install, no account, and no sound until you switch it on. The same code is free, open-source firmware for the M-VAVE FM-1, a little hardware synth.

<p align="center">
  <img src="docs/img/readme/playing.gif" width="300" alt="The screen while it plays: yarn drops onto the tune, Pancake runs after it, then Mr. Pickles wakes up and everybody scatters">
</p>

## Where it stands

<table>
<tr><td><b>In&nbsp;your&nbsp;browser</b></td><td>Up, free, and always the newest: <a href="https://ifitfitsitsits.cc/play/">ifitfitsitsits.cc/play</a></td></tr>
<tr><td><b>On&nbsp;an&nbsp;FM-1</b></td><td><b>v1.13.0-beta1.</b> <a href="https://ifitfitsitsits.cc/install/">Install it from the website</a>, after reading what to back up. <a href="docs/RELEASE-NOTES.md">What's new</a></td></tr>
<tr><td><b>How&nbsp;finished&nbsp;is&nbsp;it?</b></td><td>It's a beta, and v1's features are all in. It has been installed, played and listened to on a real FM-1 all the way through. Now it needs other people's hands. <a href="docs/SUPPORT.md">Known limits, and what hasn't been checked yet</a></td></tr>
</table>

## Meet the band

<table>
<tr><td><b>G</b></td><td>Bass. He's built like a small panther and would like you to stop looking at him. No, keep looking</td></tr>
<tr><td><b>Pancake</b></td><td>The tune. He chases every ball of yarn you throw, and he thinks you're doing brilliantly</td></tr>
<tr><td><b>Zed</b></td><td>High sparkles, and tidying up after the boys</td></tr>
<tr><td><b>Mr.&nbsp;Pickles</b></td><td>Asleep, he's the warm chords underneath. Press REC to wake him, and the whole tune goes with him</td></tr>
</table>

## Eight places to play

![Eight screens, one for each vibe: Big Room, Small Cat; Black Fur; Rust Claws; Sunbeam; 3 AM; Under the Sofa; Rainy Window; and Laser Pointer](docs/img/readme/vibes.png)

Each vibe has its own sound, tempo and feel, from a rainy window to a laser pointer. Turn PRESETS to go from one to the next.

## Your first minute

1. **Switch it on.** It's already playing. PLAY makes them nap.
2. **Tap a white key.** That's yarn.
3. **Turn KNOB 1,** then ALGORITHM. Sparkly, then silly.
4. **Press SEQ** when it's good. Caught.
5. **Press SAVE** and tap an empty box. Kept.

Gone wrong? Hold HOME. Lost? Hold GLO and touch anything: a cat tells you what it does, and nothing changes while you ask.

[How to play](docs/MANUAL.md) has the rest.

## What's in it

- **Four pets, four parts.** Send one to bed, turn one down, or let Mr. Pickles drop in
- **Yarn.** White keys throw notes that always fit. Throw the same phrase twice and it becomes the tune
- **Catch and keep.** SEQ holds the tune still; sixteen boxes keep what you like
- **PAWS ON.** Hold a key and bend the sound, in time with the beat if you want. Ask the band to make room, to finish, or to play a rhythm you tap
- **Undo that explains itself.** Hold HOME and it says what it's about to take back
- **Ask a cat.** Hold GLO and touch anything
- **It gets on with other gear.** Clock and notes in; notes and clock out over USB, a channel for each pet
- **In the browser:** the FM-1's panel or Big controls, links and files to share, a recording of the last two minutes, and sounds to borrow

## Build it yourself

You don't have to: [it's already up](https://ifitfitsitsits.cc/play/). On a Mac or Linux, with Python 3.11 or later and Pillow (`python3 -m pip install pillow`):

```
git clone --recursive https://github.com/nicholas-mercer/zoomies
cd zoomies
base/tools/setup_toolchain.sh --only zig,fm1-reader
./build.sh --web && python3 tools/get_release.py && python3 site/build.py
python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

Then open <http://127.0.0.1:8480/> and press Play in your browser. That's the whole website, with the instrument in it. [CONTRIBUTING.md](CONTRIBUTING.md) has the tests and a map of the code.

## Share what you make

A creation is a small file, or a link. Send one to somebody and they can open it in their browser or on their own FM-1. The Play page shows what a file is before it changes anything. There are four to start with in [site/examples](site/examples).

## Put it on an FM-1

[Installing Zoomies](docs/INSTALL.md) says how, what to keep first, and the way back. It replaces what's on your FM-1, so read that before anything else. Zoomies keeps its own boxes: it can't read projects or samples made with another firmware, and it has no samples of its own.

## Join in

Playing it for ten minutes and telling us where you got lost is the most useful thing there is. Even better: [watch somebody else try](docs/TESTING.md#ten-minutes-with-somebody-new). Found something odd, or have an idea? [Open an issue](https://github.com/nicholas-mercer/zoomies/issues/new/choose). There's a short form for each.
Want to build, change or fix something? Start with [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence and thanks

GPL-3.0-only. Built on [fm1-base](https://github.com/tidelands/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita, both MPL-2.0. `.github/workflows/release.yml` is adapted from
fm1-base's template and stays MPL-2.0. The website is set in Barlow, under the SIL Open Font License, and in Zoomies Pixel, which was drawn for it and shares Zoomies' license.

Not affiliated with M-VAVE. FM-1 and M-VAVE are names of their owners.

Starring G, Pancake, Zed and Mr. Pickles.
