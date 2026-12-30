# The living band on an FM-1

For one afternoon with one build. **Musical feedback doesn't have to wait for the measuring, and a good afternoon doesn't make it a release.**

**Where it stands.** Heard on a computer: "they sound better, and there will be further tweaks". No FM-1 has run this build, or any with the living band.

## The candidate

| | |
| --- | --- |
| Firmware commit | `44c47f958a815bdbcb69effd1f907dd9dcaa2d9c` |
| Base, and its BSP | `7bc43d485ee4bc3e2735f05beab88d5e897e4940`, `e2b245b032017b5978aca1dcdffe2be7933d0f48` |
| Built by | GitHub, [run 52784945701](https://github.com/nicholas-mercer/zoomies/actions/runs/52784945701), from that commit. All four jobs passed |
| The same bytes from | [run 52784948910](https://github.com/nicholas-mercer/zoomies/actions/runs/52784948910), which built it merged into `main` (`a22e5d0`, already in it) |
| On this Mac | `~/Development/zoomies-fm1-audition/packages/` |

| File there | In the run, artifact and file | For | SHA-256 |
| --- | --- | --- | --- |
| **`1-ORDINARY-zoomies-44c47f9.fwsc`** | `zoomies-fm1-test-build`, `zoomies.fwsc` | **Listening** | `b1d3c04aa9f213f41c278344167da97e5ca06c852cb3e7eb00bc3eae328c67fc` |
| `2-MEASURING-two-core-44c47f9.fwsc` | `zoomies-fm1-measuring-builds`, `zoomies-measuring.fwsc` | Measuring only | `328ed6aaefbf35d86da3b2dba1893f65ef0d58494d0b51b5cd0cb2ee756ea589` |
| `3-MEASURING-one-core-44c47f9.fwsc` | the same, `zoomies-measuring-one-core.fwsc` | Measuring only | `5d767a385d2fdf0ad949f79487878ca2979e51c2e08725ea4e4eed9f56db1f35` |
| `way-back/zoomies-1.2.4-beta1.fwsc` | [the release](https://github.com/nicholas-mercer/zoomies/releases/tag/v1.2.4-beta1) | Going back | `5157f34ee96e1fd153b90591f82ab6cad644d1481cb7999c56d617af495cfd4e` |

Each is 616,895 bytes. The first three match what the run's own log printed. That says the bytes are GitHub's. It doesn't make them signed: they aren't, and only releases are attested.
A `.rfm1` is for the host app, not for this. The artifacts expire on 30 March 2027.

**Commits after `44c47f9` on this branch are documents and a recorder.** They built packages of their own on GitHub. Those aren't the candidate. If the firmware has to change, it gets a new commit, new hashes and a new table.

**What was heard on the computer** is in `~/Development/zoomies-fm1-audition/listening-page-44c47f9/index.html`, films too. To make it again: `git checkout 44c47f9 && git submodule update --init --recursive && sh tools/listen/make.sh`, then `app/build/listen/index.html`.

## 1. Before you install

Close the Play page, the DAW and anything else that talks to the FM-1. Then, in a terminal:

```bash
cd ~/Development/zoomies-living-band
```

Check the packages. Five times `OK`:

```bash
(cd ~/Development/zoomies-fm1-audition/packages && shasum -a 256 -c SHA256SUMS)
```

Ask the FM-1 what it is. This only reads. With the release on it, it says `FM-1_6369010204`:

```bash
~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_install.py --info
```

Copy every box, and what's playing, into a new folder. This only reads too:

```bash
~/Development/zoomies/app/build/midi/bin/python tools/fm1_session.py backup --to ~/Development/zoomies-fm1-audition/backups
```

**Count the boxes it lists against the boxes screen (SAVE).** Then prove they open: this puts each through the instrument's own reader, in the simulator.

```bash
./build.sh --host && python3 tools/fm1_session.py check "$(ls -d ~/Development/zoomies-fm1-audition/backups/boxes-* | tail -1)"
```

Don't install until it says all of them open. It makes a new folder each time and never writes over one. How well the pets know you isn't in it. Tunes in the browser's Zoomies are kept separately, by that browser and address; nothing here touches them.

If that Python is gone (it sits in a build folder), make another: `python3 -m venv ~/Development/zoomies-fm1-audition/midi && ~/Development/zoomies-fm1-audition/midi/bin/pip install mido==1.3.3 python-rtmidi==1.5.8`.

## 2. Install, when you choose to

Battery charged, cable straight into the Mac. It names the package and the FM-1, then asks. Don't unplug until it's done; if it stops halfway, run it again.

```bash
~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_install.py ~/Development/zoomies-fm1-audition/packages/1-ORDINARY-zoomies-44c47f9.fwsc
```

## 3. Is it the right build?

```bash
~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_companion.py params
```

| It says | It is |
| --- | --- |
| No line "What plays" | Not the living band: still the release |
| "What plays", but no UNDER THE SOFA under "Highest load" | An earlier build of this branch |
| Both, 24 lines | **This one, or a later ordinary build** |
| Both, 49 lines | A measuring build |

Every test build says `FM-1_636900`, so the FM-1 can't prove which commit it has. The file you installed and its hash do.

**It starts with your old tune, in the old engine, and that's right.** "What plays" says `the loop`. Turning PRESETS doesn't change that: a loop stays a loop, with the old sounds and TOY BOX.

**For the new worlds: hold HOME, and keep holding (about two seconds) until it says CLEAN SLATE.** It undoes something on the way; that is put back. Now "What plays" says `the living band`.

| Then | What happens |
| --- | --- |
| Turn PRESETS | The next vibe in its new sound. BIG ROOM is first, 3 AM fifth, UNDER THE SOFA sixth, RAINY WINDOW seventh |
| Tap ARP | A new tune in the same vibe |
| Change the sound, then PRESETS | It asks for a second turn, and drops your sound |
| Change the sound, then ARP | A new tune, **your sound stays**. If that sound began in an old tune, it's still the old sound: clean slate |
| Catch with SEQ, then PRESETS | The tune comes along, in the look it was made with |
| Hold ARP | A random sound: not what's being judged |

**To compare with something you made before:** SAVE, tap its box. It plays in the engine and look it was made with. Hold HOME until it says it's undone, and let go, to come back.

## 4. Record it

One command. It reads the FM-1's counters every 5 seconds and writes them down with your notes:

```bash
~/Development/zoomies/app/build/midi/bin/python tools/fm1_session.py record --commit 44c47f958a815bdbcb69effd1f907dd9dcaa2d9c --package ~/Development/zoomies-fm1-audition/packages/1-ORDINARY-zoomies-44c47f9.fwsc
```

- **Type a note and press Enter:** it gets the time. **Start it with `+`** and it copies the current tune too: world, tune, sound, key, who's asleep.
- **What a copy hasn't got:** echoes and tails still sounding, toys and keys you were holding, yarn in the air, a drop under way, where in the song you were. Record a few seconds of sound for those.
- **`q` or Ctrl-C ends it.** Cable out: it notes the gap, looks again for about three minutes, then stops. What it had is kept.
- **It never writes to the FM-1,** and sends nothing anywhere. It doesn't know which knob you turned or which vibe was on, and it can't explain every crackle.
- **Nothing else may talk to the FM-1 meanwhile:** not the website, another terminal, or a DAW sending it SysEx. The FM-1 holds one question at a time, so answers get lost. For the MIDI test, stop the recorder first if in doubt.
- **What reading costs the FM-1 isn't known.** If something sounds wrong, stop the recorder and listen again. `--every 30` asks less often.

It ends in `sessions/session-DATE-TIME/`, which git ignores: `summary.md`, `log.jsonl`, the copies. **To hand it back,** give Claude that folder's path and your filled-in form.

For one reading without it: the `params` command above, with `> ~/Development/zoomies-fm1-audition/params-1.txt` behind it.

## 5. Does it work? Ten minutes

MASTER low, then up. Speaker first, then headphones.

- [ ] Clean slate, then the four worlds, a minute each. ARP once in each
- [ ] KNOB 1 to 4, both ends, slowly. ALGORITHM up and down
- [ ] Black keys 1 to 4: each pet to bed, and up again. PLAY: nap, wake
- [ ] SEQ: caught, let go. REC: the drop lands and leaves
- [ ] SAVE, tap an **empty** box, and write its number down. ARP, then open that box. It comes back
- [ ] PLAY to nap, wait five seconds, switch off and on. It starts playing: the same tune, and all the boxes

**No empty box? Skip that one.** Never hold a full box: that writes over it. A `+` copy keeps a tune just as well, and keeps your boxes open to the release (see [Going back](#8-going-back)).

**Stop if:** it restarts by itself, a note hangs after PLAY, a box that was full is empty, "not saved" stays in red, or it gets suddenly loud. Turn MASTER down, **leave it switched on**, and read the crash report, which is gone once it's off:

```bash
~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_remote.py log
```

The recorder reads it by itself at the start, after a gap and at the end. A short dip about ten seconds after you stop touching things is it saving, and expected.

## 6. Is it any good? Twenty to thirty minutes, or more

Five minutes or more in each, untouched at first. Then play. On headphones and on something small, at a level you'd live with.

| World | Listen for |
| --- | --- |
| BIG ROOM, SMALL CAT | Does it pull you along? Is the room big without going muddy? |
| 3 AM | Is there a pocket? Is it warm, or only soft? |
| UNDER THE SOFA | Does G say something, with a beginning and an end? Can you hear which notes on the small speaker? |
| RAINY WINDOW | Is what you liked still there? |

- **Dry, once in each:** FX, then ECHO and ROOMY all the way down. That changes the sound, so finish with a clean slate.
- **With a pedal or over MIDI, if you like, but last.** What's wrong without it is still wrong. Say so on the form.

## 7. Does it keep up? Another evening

[Measuring an FM-1](FM1-MEASURING.md), with the two measuring builds. Not today's job, and none of it has been done. What matters most: UNDER THE SOFA with everything full; long held notes and tails in BIG ROOM and RAINY WINDOW; knobs and vibes changing fast; a clock coming in and MIDI going out; one core. Then an hour by itself.

A late block at the moment of a save is expected. **One that isn't near a save is a finding,** so note what you did. Limits get looked at before measuring, not loosened after.

## 8. Going back

**An older Zoomies can't open these tunes, and one of them in a box closes all sixteen.** 1.2.4-beta1 then shows the boxes empty and says "A LATER ZOOMIES". They're untouched, and they come back when the candidate does. Installing the older one converts nothing.
Tried in the simulator with 1.2.4-beta1's own code, both ways. Not on an FM-1.

1. **Make another backup, from the candidate**, with the command in step 1. It lists which boxes hold `the living band`. Run `check` on it.
2. Take those out, one at a time. **This deletes that box, so only what's in the backup:** `~/Development/zoomies/app/build/midi/bin/python base/tools/fm1_companion.py rm box-07.zoomies` (its own number, not 07).
3. Open an old tune, PLAY to nap, wait five seconds. Otherwise the release starts with its first tune and can't remember your place.
4. Install the release, with the command in step 2 and `~/Development/zoomies-fm1-audition/packages/way-back/zoomies-1.2.4-beta1.fwsc`.

The backed-up living band tunes open in the candidate, or in a browser with this branch's preview. The public site's Play page can't open them yet.

**If it won't start:** off and on. Then on with **REC** held, and [If something goes wrong](../INSTALL.md#if-something-goes-wrong). **Never OCT− and OCT+:** that's the panel's calibration.

| Way | Done on this FM-1? |
| --- | --- |
| Zoomies over Zoomies, newer | Yes, several times |
| The candidate back to 1.2.4-beta1 | No |
| Zoomies back to M-VAVE's or other firmware | **No. Written down, not proved** |
| Recovery with REC | No |

## The form

Copy it once per session. Plain words and times are best.

| | |
| --- | --- |
| Date, build, package | Ordinary, `44c47f9`, `b1d3c04a…` |
| FM-1's memory chip, if known | 856014 |
| Heard on (speaker, headphones, MIDI, pedal), how loud | |
| Session folder | |

**Music**

| Time | World | Fresh or saved | Key, mood, tempo | Knobs moved, who's asleep | About (tone, groove, harmony, density, development, control, space, fatigue) | What I heard | What I wanted | Copy or recording |
| --- | --- | --- | --- | --- | --- | --- | --- | --- |
| | | | | | | | | |

| World | Keep this | Make this better |
| --- | --- | --- |
| BIG ROOM, SMALL CAT | | |
| 3 AM | | |
| UNDER THE SOFA | | |
| RAINY WINDOW | | |

**Faults:** crackles, dropouts, restarts, wrong or hanging notes, saves

| Time, and how long it had been on | World | What I was doing | Expected | Happened | Again? How | Recorder on? | Copy or recording |
| --- | --- | --- | --- | --- | --- | --- | --- |
| | | | | | | | |
