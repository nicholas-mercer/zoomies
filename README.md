# Zoomies

A small generative synthesizer, run by three cats and a dog. They're already playing when you switch on. Turn a knob, throw some yarn, send somebody to bed, and
keep the good bits in a cardboard box. You can't play a wrong note, and you don't need to know any music.

**[Play it in your browser](https://ifitfitsitsits.cc/play/).** Nothing to install, no account, and no sound until you switch it on. The same code is free, open-source firmware for the
M-VAVE FM-1.

![The room: four knobs at the top, the tune as a thread of yarn, and the household on the floor](docs/img/room.png)

G plays the bass. Pancake plays the tune and chases your yarn. Zed adds the sparkles and tidies up after the boys. Mr. Pickles is asleep,
which is where the warm chords come from. Press REC to wake him.

**Where it stands.** The browser version is up and works. On the FM-1, **it's running on a real one and still being tested**. The [releases](https://github.com/nicholas-mercer/zoomies/releases) are what's ready for other people; if
there are none, there's nothing to install yet. GitHub also builds an FM-1 package from every push, for our own testing. Please leave those alone unless you're helping to test. [The hardware test](docs/HARDWARE-TEST-TONIGHT.md)
says what has been tried on a real one, and what hasn't.

## Your first minute

1. **Switch it on.** It's already playing. PLAY makes them nap.
2. **Tap a white key.** That's yarn.
3. **Turn KNOB 1,** then ALGORITHM. Sparkly, then silly.
4. **Press SEQ** when it's good. Caught.
5. **Press SAVE** and tap an empty box. Kept.

Gone wrong? Hold HOME. Lost? Hold GLO and touch anything: a cat tells you what it does, and nothing changes while you ask.

[How to play](docs/MANUAL.md) has the rest.

## Build it yourself

You don't have to: [it's already up](https://ifitfitsitsits.cc/play/). On a Mac or Linux, with Python 3.11 or later and Pillow (`python3 -m pip install pillow`):

```
git clone --recursive https://github.com/nicholas-mercer/zoomies
cd zoomies
base/tools/setup_toolchain.sh --only zig,fm1-reader
./build.sh --web && python3 site/build.py
python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

Then open <http://127.0.0.1:8480/> and press Play in your browser. That's the whole website, with the instrument in it.

## Share what you make

A creation is a small file. Save one, send it to somebody, and they can open it in their browser or on their own FM-1. The Play page does both,
and shows you what a file is before it changes anything. There are four to start with in [site/examples](site/examples).

## Put it on an FM-1

[Installing Zoomies](docs/INSTALL.md) says how, what to keep first, and the way back. It replaces what's on your FM-1, so read that before anything else.

## Join in

Playing it for ten minutes and telling us where you got lost is the most useful thing there is. Found something odd, or have an idea? [Open an issue](https://github.com/nicholas-mercer/zoomies/issues/new/choose). There's a short form for each.
Want to build, change or fix something? Start with [CONTRIBUTING.md](CONTRIBUTING.md).

## Licence and thanks

GPL-3.0-only. Built on [fm1-base](https://github.com/tidelands/fm1-base) by Charles Vestal and
[felucca-bsp](https://github.com/hugelton/felucca-bsp) by Leo Kuroshita, both MPL-2.0. `.github/workflows/release.yml` is adapted from
fm1-base's template and stays MPL-2.0. The website is set in Barlow, under the SIL Open Font License, and in Zoomies Pixel, which was drawn for it and shares Zoomies' license.

Not affiliated with M-VAVE. FM-1 and M-VAVE are names of their owners.

Starring G, Pancake, Zed and Mr. Pickles.
