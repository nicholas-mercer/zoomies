# Ready to look at

> A record of its day. How sharing and backups work now, and what's tested: [sharing-and-backups/HANDOFF.md](sharing-and-backups/HANDOFF.md).

> **A record from before the launch.** The site is live now, and a merge to `main` publishes: [VERCEL-LAUNCH.md](VERCEL-LAUNCH.md). For today, [V1.1-PASS.md](V1.1-PASS.md).

29 December 2026. The website, sharing, the guides and everything a release needs are here to try. It's committed on this computer. Nothing is published, pushed or tagged.

**What is missing is the FM-1.** Zoomies has never run on one, and there is no FM-1 package with this work in it yet. That's tonight:
[HARDWARE-TEST-TONIGHT.md](HARDWARE-TEST-TONIGHT.md).

## Open it

It's built already. This serves it:

```bash
python3 -m http.server 8480 --bind 127.0.0.1 -d app/build/site
```

Then <http://127.0.0.1:8480/>. It keeps its boxes apart from the ones in your other tab, because the address is another.

To build it all again and test it, which takes a few seconds:

```bash
./tests/run_site.sh
```

## Five minutes

1. **The front page.** Would you know what this is, and want to press the button?
2. **Creations, "Try it" on Playful.** It waits for you. Switch on, and it asks before it takes over. Press "Play it now".
3. **Make it yours.** Turn ALGORITHM, throw some yarn, press SEQ.
4. **"Save to this computer".** Then press ARP to lose it, and open the file you just saved. It's back.
5. **Open Wild, and press "Never mind".** Nothing changed.
6. **"The sixteen boxes".** Put something in box 1, reload the page, switch on. Still there.
7. **Your phone, if you like.** The page fits. Sideways gives bigger controls.

## What there is

| | |
| --- | --- |
| [README](../README.md) | What it is, the first minute, where it stands |
| [How to play](MANUAL.md) | By what you want to do, then every control. Also a page of the site |
| [Installing](INSTALL.md) | What to keep first, updating, going back, when it goes wrong. Also a page, closed until there is a release |
| [Joining in](../CONTRIBUTING.md), [one key press](ARCHITECTURE.md) | For somebody who wants to change something |
| [The website on Vercel](VERCEL-LAUNCH.md) | Settings, the domain, the words file's address and checksum, what to check, taking it back |
| [Publishing](PUBLISHING.md) | Go or no-go, the address, the release, taking it back |
| [Release notes](RELEASE-NOTES.md) | Text for the day, with the limits in it |
| `site/` | The website: plain files, one Python script, nothing to install. How it looks and talks: [SITE-STYLE-PASS.md](SITE-STYLE-PASS.md), then [SITE-REFINEMENT.md](SITE-REFINEMENT.md) |
| `site/examples/` | GRUMPY TOEBEANS, MOONLIT WHISKERS, COZY LOAF, SLEEPY SARDINE. `site/make_examples.py` made them by playing the simulator |
| `.github/` | Two short forms for problems and ideas; the site built and tested on every push; the build Vercel runs, tried on every push; nothing there publishes |

Sharing uses the files and the USB protocol that were there. Inside the browser, one small file was added, `app/web.c`, which lets the page ask the
firmware's own code what a file is. **The music, sound, pets, saves and controls did not change for this:** the RemoteFM1 package is byte for byte what it was
before.

## What was checked, and what that means

| | How | Says nothing about |
| --- | --- | --- |
| The instrument | `./tests/run_tests.sh`: all passed | How it sounds. How it runs on an FM-1 |
| Sharing | 26 checks: the site's code against the simulator over the real protocol. Cut off, damaged, too big, busy, changed meanwhile, answers lost | USB |
| The site | 20 checks: every link, picture and anchor, with an installer and without, contrast, no sound by itself, the words files, nobody named | |
| In a browser, muted, by driving the page | A fresh start, save, open, "Never mind", bad files, boxes, the zip, reload, two tabs, storage refusing, keyboard alone, phone size, at `/` and in a folder | Safari, Firefox, a real phone, a real screen reader |
| "An FM-1's, on USB" | The same page with a **pretend** FM-1: MIDI refused, none found, gone quiet, unplugged | **A real FM-1 on a real cable. Not tested** |

Nobody has listened to this build: the browser checks were done with the sound off. The two GitHub workflows have been read and parsed, not run.

### Exactly what was built

On top of `04a3626ddb15d6a7ffa3b7cdd76300719ed9aa6c`, with fm1-base at `7bc43d485ee4bc3e2735f05beab88d5e897e4940`, and the launch commit that brought this file.
The firmware's source is `app/`, whose git tree is `5fa82dbc6c5e22dbb7e3f08393263065625ca7c1`. `git rev-parse HEAD:app` says the same if nothing moved.

| File | Bytes | SHA-256 |
| --- | --- | --- |
| `app/build/emu/app.wasm`, the browser version | 259,516 | `245e97e2bd4767300191619aba72177e8d4e5ba26cda715db884489d8e9e79f0` |
| `app/build/rfm1/zoomies-dev+04a3626.rfm1`, for the RemoteFM1 app | 330,413 | `ac605ab8d19e949dc693b830284c4f8d3056488330055fb9e4d2560011439bc6` |
| `zoomies.fwsc`, **for an FM-1** | none | `./build.sh` stops: no chip maker's SDK on this Mac |

The `.rfm1` has the last commit in its name, but this work in it. An earlier message said "FM-1 builds work". That was this file, and it was wrong to call it that.

The last FM-1 package GitHub made is from `04a3626`. **Don't test that one:** it has none of this, and none of the save fixes before it.

## In the way

1. **A package for tonight** needs a push, or Docker on this Mac with `base/tools/setup_toolchain.sh --only jieli,ac79-sdk`.
2. **How saving sounds** on an FM-1. It stops everything for a moment. That could be fine, or it could mean a change first.
3. **The address.** You own `ifitfitsitsits.cc`, and the site is built for it, but DNS, hosting and HTTPS aren't set up: [VERCEL-LAUNCH.md](VERCEL-LAUNCH.md). The firmware looks for a screen reader's
   words there too, and that's compiled in, so the address has to work before the first release.
4. **Your email address** in the commits, before the repository opens.
5. **The other memory chip.** Yours is one of two.

## When the address works

| Set | In | To |
| --- | --- | --- |
| `base_url` | `site/site.toml` | Done: `https://ifitfitsitsits.cc/` |
| `repo_public` | `site/site.toml` | `true`, once it is |
| `# url:` | `app/words.tsv` | Done: `https://ifitfitsitsits.cc/words/` |
| `install` | `app/fm1.toml` | `https://ifitfitsitsits.cc/installer/`. Only when it's really there |

The install page opens when the site is built with a release: `python3 site/build.py --package zoomies-1.0.fwsc --version 1.0`, or "Try the website with a release" on GitHub.
[PUBLISHING.md](PUBLISHING.md) has the order.
