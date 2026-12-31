# Tonight, on the FM-1

The first time Zoomies meets a real one. Stages 0 to 5 need one FM-1 running SHRUB, this Mac and headphones: about an hour and a half, plus an hour it plays by itself.
Stop after any stage. The order is by what matters most.

**Every box and result here is blank unless somebody did it on an FM-1.** Nothing in the simulator counts.

> **So far, on one FM-1 (29 December 2026, the package below):** SHRUB, then M-VAVE V16, then Zoomies, all installed with stage 1's tool. It restarted properly and recorded no crash.
> By ear: Big Room and Toy Box good. Rainy Window and 3 AM laggy, Sunbeam a little rough after a second or two. Black Fur, Rust Claws and Laser Pointer rough. That is the order of how
> much work each one is, so the next build does that work in about half the time.
>
> **That next build** (GitHub run `52643664734`, commit `ca665a0`): both cores on, 51 to 75 % load across the eight vibes, no notes dropped, over half an hour of Rust Claws without a restart. Left alone,
> the only blocks that came late were five minutes apart, as the pets' saves are, and the gaps could be heard. The build after it saves less often while it plays, and fades around each save.
>
> **The one after that** (GitHub run `52650493865`, commit `3dcc0c7`): the gap when it saves is "way softer now". 75 % load at most, no notes dropped, four late blocks in all. Black Fur and Big Room not played yet on this build.
> **The release, 1.1.0-beta1** (the draft's own package, commit `c943a4f`): installed over the test build in 18 seconds. "Running fine, restarting, saving."
> **The second release, 1.2.4-beta1** (30 December 2026, the draft's own package, commit `7a7e69a`): installed with the same tool. "Runs great." Its load hasn't been read yet.
> **Not yet known:** whether Rust Claws, Black Fur and Laser Pointer sound clean, an hour by itself, installing from the website, and the way home from Zoomies.
>
> **This FM-1 has the older memory chip, 856014,** with M-VAVE's own bootloader. M-Flasher 0.13.0 put it in download mode from Zoomies, read the whole memory, and called the firmware OK. The other chip, B36014, is untested.

> **Two power-on keys that will catch you out**
>
> | Held while switching on | SHRUB | Zoomies |
> | --- | --- | --- |
> | **OCT− and OCT+** | USB recovery | **Panel setup. Don't: it changes how the panel is calibrated** |
> | **REC** | | The chip's own update mode: this is the recovery key |

## Your record

| | |
| --- | --- |
| Date | |
| SHRUB's version (GLO, last page, INFO) | |
| Memory chip (stage 1 prints it, if the firmware says. Zoomies doesn't: M-Flasher does, in download mode) | 856014 |
| M-VAVE logo under the screen? | |
| Power: battery, or USB from what | |
| Package | `zoomies.fwsc` from GitHub run `52626109930` |
| Made from commit | `563c906ff2709b2a5d46188625209e01dad15665`, clean, built by GitHub |
| Its SHA-256 | `3a776cabcc875fc44df976527056ebdf4f565480096d5c2822a6f46dde779de3` |
| Its identity | `FM-1_636900`: a development package, unsigned |

**Why that build, when there is newer work?** The v1.1 pass changed the website and documents, and nothing in `app/`, `base/` or `build.sh`. This is the same firmware, and it exists already. If you
change the firmware before testing, use [another build](#another-build) and write down its numbers instead.

## Stage 0. The way back, before anything is written

Three different things, and you want all of them:

| | What it saves | What it can't do |
| --- | --- | --- |
| SHRUB's bank (`.shrubbank`) | All 128 slots, wavetables, drum patterns and the MIDI map | Bring back a firmware |
| SHRUB's package and M-VAVE's | The two firmwares | Bring back your sounds |
| Zoomies' "Save every box" | Your Zoomies creations | Anything about SHRUB |

A copy of the whole memory is a fourth. It's [advanced](#advanced-another-evening), and the tool that comes with our base can only write M-VAVE's firmware back, not that copy.

1. In Chrome, open <https://shrub.audio/editor/> and **Connect**. In the LIBRARY, press **Get from FM-1**, then **Bank > Save Bank As…**.
2. **Prove it.** Reload the page without connecting, open that `.shrubbank`, and play three sounds you made yourself.
3. Save the SHRUB package: <https://shrub.audio/editor/install>, "Download .fwsc". It gives you today's version, which may be newer than yours.
4. Save M-VAVE's firmware from <https://www.m-vave.com/download>. Keep the name `FM-1.fwsc`, put it in `app/build/fm1/`, and look at its fingerprint:

```bash
shasum -a 256 app/build/fm1/FM-1.fwsc
```

`d017fb65e70aca97ee29d944470c3515a74581df5c0576bf70de917c7b2b61d5` is V16, as our base knows it. Anything else: it may be a newer version. Stop and find out which.

- [ ] The bank opens on its own, and my own sounds are in it
- [ ] I have both packages, and M-VAVE's fingerprint matches
- [ ] The battery is well charged, and a cable that carries data goes straight into the Mac

> **Stop here unless all three are ticked.** SHRUB's installer finds an FM-1 running SHRUB or M-VAVE's firmware, and says that from anything else you put M-VAVE's on first. So the way home is
> **Zoomies → M-VAVE → SHRUB**, and it depends on both files.

## Stage 1. The tools and the package

The installer is our base's own, on this Mac, over USB. It needs two small Python packages, at the versions the base pins:

```bash
python3 -m venv app/build/midi
```

```bash
app/build/midi/bin/pip install --only-binary :all: mido==1.3.3 python-rtmidi==1.5.8
```

The package, by its run number, never "the latest":

```bash
gh run view 52626109930 --json headSha,conclusion
```

```bash
gh run download 52626109930 --name zoomies-fm1-test-build --dir app/build/fm1
```

```bash
shasum -a 256 app/build/fm1/zoomies.fwsc
```

GitHub keeps it until 29 March 2027. The fingerprint must match the table. That says these are the bytes GitHub made. It doesn't say they work.

Now plug the FM-1 in, close every tab and program that might be using it, and ask who it is. This writes nothing:

```bash
app/build/midi/bin/python base/tools/fm1_install.py --info
```

It prints the firmware, and `flash:` with the chip (856014 or B36014) if that firmware says. SHRUB may not. Write down what you see.

- [ ] The commit and the fingerprint are the ones in the table
- [ ] It found the FM-1

**It didn't find it?** Another cable, then another port. On a laptop: System Settings, Privacy & Security, "Allow accessories to connect". Don't go on by guessing.

## Stage 2. Out and in again

**First to M-VAVE's firmware.** That's the first half of the way home, done while SHRUB still works. Zoomies then goes on from there.

```bash
app/build/midi/bin/python base/tools/fm1_install.py app/build/fm1/FM-1.fwsc
```

It names the package and the FM-1, and asks before it writes. **Leave the cable and the power alone until it says it's done.** It may say the identity is not what it expected, because M-VAVE's firmware
names itself its own way: the screen tells you. If this tool can't do it from SHRUB, use M-VAVE's own M-UPGRADE, as SHRUB's guide says.

- [ ] M-VAVE's firmware starts, plays, and does it again after switching off and on

> **Stop if not.** Put SHRUB back with its installer, and leave Zoomies for another day.

**Then Zoomies:**

```bash
app/build/midi/bin/python base/tools/fm1_install.py app/build/fm1/zoomies.fwsc
```

Before you say yes, it should show `package: FM-1_636900`. Volume down first.

- [ ] It finished, and named `FM-1_636900`
- [ ] It restarted into the room, and they were playing
- [ ] The same after switching off and on

### If it goes wrong

| What you see | Do this |
| --- | --- |
| It stopped partway | It stays in update mode. Plug in, run the same command again |
| It starts, but isn't found on USB | Off, then on with **REC** held. That's the chip's own update mode |
| It restarts over and over | Let it. After two failed starts it tries a safe mode, after four it goes to the chip's update mode |
| It's dark, and the Mac shows `WL80UBOOT1.00` or `WL82 UBOOT1.00`, or a disk it can't read | That is the update mode. **Ignore, never Initialize.** Then the rescue below |
| Nothing at all, on any cable | Stop. Don't try one tool after another. Read <https://thefirmwarehub.com/tools/rescue/> and ask there |

The rescue puts M-VAVE's firmware back through the chip's update mode, and saves the whole memory first. Look before you write: without `--write` it only reads.

```bash
python3 -m venv ~/fm1-rescue && ~/fm1-rescue/bin/pip install pyusb libusb-package
```

```bash
sudo ~/fm1-rescue/bin/python base/bsp/tools/fm1_rescue.py app/build/fm1/FM-1.fwsc
```

The same line with `--write` at the end writes. It takes M-VAVE's exact V15 or V16 only, and only the one whose start-up code is already on your FM-1. It also downloads a small loader from another
project, checked against a fingerprint. M-Flasher, which the rescue page names for both chips, is the other way. **Don't install a replacement bootloader tonight.**

## Stage 3. Ten minutes: does it work?

Speaker first and quiet, then headphones **on the table**, then on your ears.

| Do this | It should | What happened |
| --- | --- | --- |
| MASTER from nothing to loud | Rise smoothly from silence | |
| PLAY, twice | Nap, then play. No note left hanging | |
| Every knob, one at a time, to the right | Go up. The four knobs match the names above them, left to right | |
| All 16 white keys, 11 black, every button | Do what [the manual](MANUAL.md#every-control) says | |
| Hold GLO, touch things, tap GLO | The right cat answers, nothing changes, then it goes back. Readable at arm's length | |
| SEQ on a good bit | Say "caught", and go round the same | |
| SAVE, tap an empty box | A pet in it. The music carries on, maybe after a gap | |
| Change the sound, then open the box | It's back as it was | |
| SURPRISE, then hold HOME | Back to before | |
| **Wait a minute. Off for ten seconds, on** | **The box is still there** | |

The last one matters more than it looks. On FM-1s with the newer chip (B36014), firmware that doesn't know it plays perfectly, says it saved, and forgets everything at power-off. Our base knows both
chips on paper. This is the first proof.

**Files, over USB.** Serve the website from here, open it in Chrome, and choose "An FM-1 over USB" under Keep and share:

```bash
python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

<http://127.0.0.1:8480/play/> (No `app/build/site`? The Play page at ifitfitsitsits.cc does the same.)

- [ ] Connect says which version
- [ ] Save to this computer, change things, open the file, Play it now: it's back
- [ ] Save every box: one zip, with everything in it
- [ ] Put an example in a full box: it asks first, and it's there after off and on
- [ ] Pull the cable **while nothing is being sent**: the page says so. Plug in, Connect: it carries on

> **Stop, and go to stage 5, if** a box is gone after power-off, it restarts by itself, or it doesn't start once.

## Stage 4. What only your ears can say

### Saving makes a gap. Is it bearable?

**This is the big question.** Writing to memory stops everything on the chip for a moment, the sound too, so Zoomies hushes itself around a save.

| Do this | Listen for | What I heard |
| --- | --- | --- |
| Turn a knob, then leave it alone for a minute | One soft dip, about ten seconds later. Then none | |
| Keep turning knobs for three minutes | A dip or two, a minute or more apart | |
| Pack a box in the middle of a phrase | A gap right as you pack | |
| The same three, in headphones | Silence, or a click, or a thump? A thump is worst | |

- [ ] I could play a friend's party with it
- [ ] I'd notice, but fine
- [ ] No. It has to change before anyone else gets it

### Loud in the wrong places

- [ ] The drop (REC) isn't a shock in headphones
- [ ] The second knock, halfway through Mr. Pickles' lap, sounds meant
- [ ] G's extra bass after the drop is there in headphones, and doesn't rattle the speaker
- [ ] Every effect at its highest is a sound, not a mistake: SPACE, all four knobs, one at a time
- [ ] Nothing hisses, hums or whines when they nap

### Does it keep up?

Your ears come first. A build made after 29 December also counts: play each vibe for 20 seconds, then

```bash
app/build/midi/bin/python base/tools/fm1_companion.py params
```

`Highest load` should stay under about 80 %, `Blocks too late` should be 0 (a save adds a few), and `Cores` should be 2. It starts again from nothing at power-off. How it runs on a computer says nothing about this.

- [ ] **Ten minutes, everything on:** LASER POINTER, ALGORITHM all the way up, every knob on SPACE up, all four awake, REC, then hold black keys 6 to 10 one after another. No crackle, no stutter,
      and the screen keeps moving
- [ ] **An hour like that by itself.** No dropout, no restart. Worst thing heard, and when: ______
- [ ] Battery alone, USB alone, and pulling USB out while it plays on battery

> **Stop if** it gets hot, restarts, or makes a noise you wouldn't want in headphones.

## Stage 5. Home again

Save every box first. Then:

```bash
app/build/midi/bin/python base/tools/fm1_install.py app/build/fm1/FM-1.fwsc
```

Then SHRUB from <https://shrub.audio/editor/install>, and your bank from the editor: open the `.shrubbank`, **Send to FM-1**.

- [ ] M-VAVE's firmware went on **from Zoomies**, and started
- [ ] SHRUB is back, and three of my own sounds play as before
- [ ] Or: I left Zoomies on it, on purpose, and I know the first box is still unproven

## If you have the gear

These wait until you do. They aren't part of tonight's yes or no, except the second chip before any release.

| Needs | Try | It should | What happened |
| --- | --- | --- | --- |
| Something that sends clock into the jack | Start, stop, a tempo change, pull the lead | Follow, and keep the last tempo when the clock goes | |
| Music software | Notes on channels 1 to 4. PLAY. Then pull the cable mid-note and plug in again | Every note ends. Nothing hangs or comes late | |
| Clock from the software too | Both at once | The first one leads | |
| **An FM-1 with the other chip** | Stages 0 to 5 again | **Until then only one of the two is tested, whatever the package says** | |
| Someone who has never seen it | Hand it over, say nothing for five minutes | What did they try first? | |

## Another build

Only if the firmware changed, or that run is gone. The chip maker's compiler doesn't run on this Mac, and there is no Docker or podman here, so `./build.sh` stops: that's expected. GitHub builds one
for every pull request, and for `main`.

1. Commit, push the branch, wait for "Test and build" to go green.
2. Find **the run for that exact commit**:

```bash
gh run list --workflow "Test and build" --commit "$(git rev-parse HEAD)" --event push
```

3. Put its number in the commands of stage 1. `headSha` must be your commit, and the fingerprint is the one printed in that run's log, under `sha256sum app/build/zoomies.fwsc`.

**What isn't a substitute:** an `.rfm1` file, which is for the RemoteFM1 app. A build of another commit. The browser version.

**Why not the browser installer?** `site/build.py --package` makes that page for release packages only: the base's installer refuses the identity a push gives, and this file used to tell you
otherwise. A release needs a public repository, a tag and an install address, and it's signed so that anyone can check GitHub built it from the source. This one isn't: you trust it because you
fetched it from your own repository and its fingerprint matches the log. The public site has no installer, and tonight doesn't change that.

## Advanced, another evening

These can leave an FM-1 that doesn't start. Only with all of this true:

- [ ] Stages 0 to 5 are done, the way home included
- [ ] I've read all of [the rescue tool's notes](../base/bsp/tools/fm1_rescue.py), and it has made its backup of the whole memory once, without `--write`
- [ ] I'm ready for this one to stay broken for a while

Then, sitting next to it, never by itself:

- [ ] Power gone during a box save, ten times. Afterwards the boxes are the old ones or the new ones, never a mix
- [ ] An install cut off halfway, then run again

## How did it go?

| | |
| --- | --- |
| Good enough for a few testers? | |
| What must change first | |
| The package's fingerprint, again | |

If it crashed, leave it switched on and copy what this says:

```bash
app/build/midi/bin/python base/tools/fm1_remote.py log
```

Then [PUBLISHING.md](PUBLISHING.md) has the go or no-go list, and [BETA-PLAN.md](BETA-PLAN.md) what a good answer unlocks.
