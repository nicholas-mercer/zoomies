# Letting other people have it

How the website goes up, how the source opens, how a release is made, and what has to be true first. **A push or a merge to `main` publishes the website.** Any other branch only
gets a private preview, and a version tag ends in a draft that only you can see.

## Go or no-go

**The website, with the browser version.** Up since 29 December 2026. The same list again for each change:

- [ ] "Test and build" is green on the pull request. It leaves out what the change can't touch, and doesn't run again on `main` for the same files: [which](../tools/what_changed.py)
- [ ] You've played with it for ten minutes, with sound, on a computer and on a phone
- [ ] You're happy with the four examples as the first thing a stranger hears

**The source.**

- [x] The name and email address on every commit: fine for anyone to read. Decided 29 December 2026
- [ ] Nothing in the history you'd mind strangers reading. [What was found](V1.1-PASS.md#what-opening-the-repository-shows), by kind

**A release for the FM-1.** All of the above, and:

- [ ] Stages 0 to 5 of [HARDWARE-TEST-TONIGHT.md](HARDWARE-TEST-TONIGHT.md) done on the draft's own package, and filled in
- [ ] The gap when it saves is acceptable, in your own words
- [ ] An hour with no dropout, no restart
- [ ] Back to the old firmware, and it worked
- [ ] The other memory chip tested by somebody, or the release notes say it hasn't been
- [ ] The site is up, and `install` in `app/fm1.toml` is where its installer page will be
- [ ] [RELEASE-NOTES.md](RELEASE-NOTES.md) says what is true today

One "no" is a no. Fix it, or say it plainly in the notes and call it a beta: `v1.1.0-beta1`.

**Out so far:** v1.1.0-beta1 (29 December 2026) and v1.2.4-beta1 (30 December 2026), both on one FM-1 first. Then v1.3.0-beta1 (30 December 2026), which Nicholas chose to put out before it had been on an FM-1. Then v1.4.0-beta1 (30 December 2026), after its test build had just started on one FM-1. Then v1.5.0-beta1 (30 December 2026), after its test build had one session on one FM-1, in three places of nine. Then v1.6.0-beta1 (30 December 2026), which Nicholas chose to put out before any FM-1 result was in. Then v1.6.1-beta1 (30 December 2026): the same sound, music and saving, put out on his word without the hardware test above. Then v1.6.2-beta1 (31 December 2026): the same instrument again, put out on his word that it works fine on his FM-1, with no hardware test filled in. Then v1.7.0-beta1 (31 December 2026), which Nicholas chose to put out before any FM-1 had run it. Then v1.7.1-beta1 (31 December 2026), clearer words and marks and a few fixes, the same sound, put out on his word before any FM-1 had run it. Then v1.7.2-beta1 (31 December 2026): boxes that can't be read are said to be so, HOME does what it said, the same sound, put out on his word ("working on device"), with no hardware test filled in. Then v1.8.0-beta1 (31 December 2026): PAWS ON in time with the music, behind FX, put out on his word before any FM-1 had run it. Then v1.8.1-beta1 (31 December 2026): the same instrument again, with the Workbench's way to other instruments beside it, put out on his word with no hardware test filled in. Then v1.8.2-beta1 (31 December 2026): notes that come back after two bars, and a save every five minutes at most, put out on his word. The first had ten minutes on his FM-1 in a test build; the second had none. Then v1.9.0-beta1 (31 December 2026): a livelier WIGGLE and TOUCH, chosen by ear on a computer, put out on his word before any FM-1 had run it. Then v1.10.0-beta1 (1 January 2027): new sounds for three places, and CHOP and SNAG, put out on his word before anybody had listened to them or any FM-1 had run them. Then v1.10.1-beta1 (1 January 2027): RUST CLAWS' chords survive one loudspeaker, chosen by ear on a computer, put out on his word that it ran on his FM-1, with no hardware test filled in and before the released package had been on one. Then v1.11.0-beta1 (1 January 2027): a sound goes on and the tune plays on, put out on his word that its test build ran fine on his FM-1, with no hardware test filled in and before the released package had been on one. Then v1.12.0-beta1 (1 January 2027): room for the tune and a finish, put out on his word that its test build works on his FM-1, with no hardware test filled in, before the released package had been on one and before anybody had listened to it. Then v1.13.0-beta1 (1 January 2027), which is the one the website installs: YOUR GROOVE, and a note that hung over MIDI let go, put out on his word that he had tested the candidate and then installed the draft's own package, with no details and no hardware test filled in. The numbers between them were steps on the way and were never released. No finished version is out: all twenty are betas.

## Opening the source

**Done: it has been public since 29 December 2026.** This is how, for the next time.

In this order. Each step can be checked before the next.

1. **The name and email on the commits** stay as they are. That's decided.
2. **Look at what else opens with it:** the two pull requests and Vercel's comment on one, every Actions run with its log and packages, and the branches. Delete the branches you're done with.
3. Run the tests, merge what you want people to see first, and check the live site.
4. On GitHub: Settings, General, Danger Zone, **Change visibility**. Then Settings, Actions, General: ask for approval before workflows run for outside contributors.
5. **Check it signed out,** in a private window or like this. Both should say `200`:

```bash
curl -sS -o /dev/null -w '%{http_code}\n' "$(sed -n 's/^repo = "\(.*\)"/\1/p' app/fm1.toml)"
```

```bash
curl -sS -o /dev/null -w '%{http_code}\n' "$(sed -n 's/^repo = "\(.*\)"/\1/p' app/fm1.toml)/blob/main/LICENSE"
```

6. **Only then** set `repo_public = true` in `site/site.toml`, on a branch. Run `./tests/run_site.sh`, look at About, and merge. That publishes the links to the source and the feedback form. If you
   make the repository private again, set it back first.
7. On GitHub, give the repository a description, the site's address, and topics such as `synthesizer`, `generative-music`, `fm-1`, `webassembly`.

## The website

```bash
./tests/run_site.sh
```

That builds everything into `app/build/site` and tests it. The folder is the whole site: plain files, no server behind it, nothing to install. It works at the top of
a domain or in a folder of one, without being told which. Any host that serves files will do.

`site/site.toml` has the things it can't know:

| | |
| --- | --- |
| `base_url` | Its address, with a slash at the end: `https://ifitfitsitsits.cc/`. It only goes in the canonical links, the sitemap, `robots.txt`, and the picture other sites show with a link. Previews on this computer or in a folder work whatever it says |
| `repo_public` | `true` once anyone can open the repository. Until then no page links to it, and the feedback section says there's no public place yet |
| `release`, `release_sha256` | The FM-1 release the installer page offers, and its checksum. Empty: no installer. [How](#a-release) |
| `source_archive` | `true` puts the source of the build on the site, without opening the repository. Off until you decide: [why](VERCEL-LAUNCH.md#6-afterwards) |

### On Vercel

Vercel is the one place it goes up from: [VERCEL-LAUNCH.md](VERCEL-LAUNCH.md) has the settings, the domain, what to check and how to take it back. Its build is
`bash tools/build_vercel.sh`, which starts from a bare checkout. GitHub Pages is off. Leave it off, so that there aren't two copies.

**Settle on one address before you share it.** Two things stick to it:

- **Boxes in the browser.** A browser keeps them per address. Boxes made on `localhost` or on a preview won't be on `ifitfitsitsits.cc`, and
  nothing moves or erases them. To carry them over, use "Save every box" at the old address and open the files at the new one. Moving Zoomies to a folder of the
  same domain later wouldn't lose them.
- **Addresses inside the firmware.** The `# url:` line in `app/words.tsv` is where a screen reader looks for an FM-1's words, and it's compiled in. It says
  `https://ifitfitsitsits.cc/words/`, so that address has to stay up. The same goes for `install` in `app/fm1.toml`.
- **Old words files.** Each firmware asks for its own file in `app/web/words/` by name, so one that was released can never go away. Git keeps them, and the build
  stops if one was changed, deleted or not committed.

## A release

The repository has to be public first: signing needs it, and so does the installer. "1.1.0-beta1" below stands for whatever the number is.

1. `install` in `app/fm1.toml` is `https://ifitfitsitsits.cc/installer/`. A release refuses to build without it. For the first release, the page itself comes in step 7, a few minutes after the release does.
2. Bring [RELEASE-NOTES.md](RELEASE-NOTES.md) up to date. Merge, and wait for green.
3. Tag that commit: `git tag v1.1.0-beta1` and `git push origin v1.1.0-beta1`.
4. GitHub builds, tests, signs and checks it, and leaves a **draft**. Open it, and put the release notes in, without the box at the top.
   Don't start from GitHub's "Create a new release" button: that publishes a release with no firmware in it, and the build then refuses to touch it.
5. **Install the draft's `.fwsc` on your FM-1** with `base/tools/fm1_install.py`, and go through the hardware test with it. For a later, smaller release, ten minutes of playing. It is not the same file as the test build of a push.
6. Publish the draft.
7. On a branch, name it in `site/site.toml`: `release = "1.1.0-beta1"`, and `release_sha256` as the release's `SHA256SUMS` has it for the `.fwsc`. Look at the preview's install page, and merge. **That puts the installer up.**
   In the same change, bring README's badge and "Where it stands" up to date. The badge can follow the releases by itself from then on:
   `https://img.shields.io/github/v/release/nicholas-mercer/zoomies?include_prereleases&label=FM-1`.
8. Install it once more, from the live page this time, as a stranger would.

From then on every build of the site fetches that same file from the public release, and stops if it's missing or a single byte is different. A stopped build changes nothing: the site that's up stays up.
So the site can change as often as you like without touching what people install. A new release is a new version and a new checksum there.

"Try the website with a release" on GitHub makes the site around any published release, signature checked, for you to look at. It publishes nothing.

The number is two or three parts of two digits at most, `1.1` or `1.1.0`, and `-beta1` after it if it isn't finished. The beta and the finished one share an identity on the FM-1 (`FM-1_6369010100`), so
don't use "is it installed?" to tell them apart: look at the version on the Play page.

The Firmware Hub, where FM-1 owners look, lists a firmware only once it has been tested on a real FM-1, and wants an `fmhub.json` in the repository: [their rules](https://thefirmwarehub.com/submit/).

## Taking it back

- **The website:** Instant Rollback on Vercel, or a `git revert`. Keep every words file: [how](VERCEL-LAUNCH.md#6-afterwards).
- **A release:** first empty `release` and `release_sha256` in `site/site.toml` (or put the last good ones back), and merge. When the installer is gone from the live site, `gh release edit v1.1.0 --draft=true`
  hides the release. In that order: the site can't be built while it names a release nobody can fetch. People who have it still have it, so say something.
- **A bad version never gets its number again.** Fix it and go up one.

## What each file is

| File | For | From |
| --- | --- | --- |
| `zoomies-1.1.0.fwsc` | **An FM-1** | GitHub, on a tag. `zoomies.fwsc` is the unsigned test build of a push |
| `zoomies-1.1.0.rfm1` | The RemoteFM1 app. Not an FM-1 | GitHub, on a tag. `./build.sh --rfm1` here |
| `app/build/emu/` | A browser: the instrument alone | `./build.sh --web` |
| `app/build/site/` | A browser: the website, with that in it | `python3 site/build.py` |
| `app/build/host/zoomies_host` | Tests | `./build.sh --host` |
