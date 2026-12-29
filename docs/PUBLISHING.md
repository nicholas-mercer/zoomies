# Letting other people have it

How the website goes up, how a release is made, and what has to be true first. Once Vercel is connected, **a push to `main` publishes the website**. Any other branch only
gets a private preview, and a version tag ends in a draft that only you can see.

## Go or no-go

**The website, with the browser version.** Can go without an FM-1 ever being touched.

- [ ] "Test and build" is green on the commit
- [ ] You've played with it for ten minutes, with sound, on a computer and on a phone
- [ ] You're happy with the four examples as the first thing a stranger hears
- [ ] `ifitfitsitsits.cc` points at the host and opens over HTTPS. Owning the name doesn't do either

**The source.**

- [ ] You've decided about your email address. Every commit so far carries one, and anyone will be able to read it. Changing that later means
      rewriting history, so decide before, not after
- [ ] Nothing in the history you'd mind strangers reading

**A release for the FM-1.** All of the above, and:

- [ ] Parts 1 to 4 of [HARDWARE-TEST-TONIGHT.md](HARDWARE-TEST-TONIGHT.md) done on the build of *this* commit, and filled in
- [ ] The gap when it saves is acceptable, in your own words
- [ ] An hour with no dropout, no restart
- [ ] Back to the old firmware, and it worked
- [ ] The other memory chip tested by somebody, or the release notes say it hasn't been
- [ ] The site is up, and its installer page is the address in `app/fm1.toml`
- [ ] [RELEASE-NOTES.md](RELEASE-NOTES.md) says what is true today

One "no" is a no. Fix it, or say it plainly in the notes and call it a beta: `v1.0-beta1`.

## The website

```bash
./tests/run_site.sh
```

That builds everything into `app/build/site` and tests it. The folder is the whole site: plain files, no server behind it, nothing to install. It works at the top of
a domain or in a folder of one, without being told which. Any host that serves files will do.

`site/site.toml` has the things it can't know:

| | |
| --- | --- |
| `base_url` | Its address, with a slash at the end: `https://ifitfitsitsits.cc/`. It only goes in the canonical links, and the picture other sites show with a link. Previews on this computer or in a folder work whatever it says |
| `repo_public` | `true` once anyone can open the repository. Until then no page links to it, and the feedback section says there's no public place yet |
| `source_archive` | `true` puts the source of the build on the site, without opening the repository. Off until you decide: [why](VERCEL-LAUNCH.md#6-afterwards) |

### On Vercel

Vercel is the one place it goes up from: [VERCEL-LAUNCH.md](VERCEL-LAUNCH.md) has the settings, the domain, what to check and how to take it back. Its build is
`bash tools/build_vercel.sh`, which starts from a bare checkout. GitHub Pages is off. Leave it off, so that there aren't two copies.

**Settle on one address before you share it.** Two things stick to it:

- **Boxes in the browser.** A browser keeps them per address. Boxes made on `localhost` or on a preview won't be on `ifitfitsitsits.cc`, and
  nothing moves or erases them. To carry them over, use "Save every box" at the old address and open the files at the new one. Moving Zoomies to a folder of the
  same domain later wouldn't lose them.
- **Addresses inside the firmware.** The `# url:` line in `app/words.tsv` is where a screen reader looks for an FM-1's words, and it's compiled in. It says
  `https://ifitfitsitsits.cc/words/`, so that address has to be up before anyone gets a release. The same goes for `install` in `app/fm1.toml`, which is still empty.
- **Old words files.** Each firmware asks for its own file in `app/web/words/` by name, so one that was released can never go away. Git keeps them, and the build
  stops if one was changed, deleted or not committed.

## A release

1. In `app/fm1.toml`, set `install` to the real address of the installer page, which would be `https://ifitfitsitsits.cc/installer/` once that page is really there. A release refuses to build without it, on
   purpose: please don't put in one that isn't there.
2. Make the repository public. Signing needs it.
3. Commit, push, wait for green. Then tag that commit: `git tag v1.0` and `git push origin v1.0`.
4. GitHub builds, tests, signs and checks it, and leaves a **draft**. Open it, and put [RELEASE-NOTES.md](RELEASE-NOTES.md) in.
5. Download the `.fwsc` from the draft and install *that one* on your FM-1. It is not the same file as the test build. Ten minutes of playing.
6. Build the site around it, look at the installer page, and put the site up:

```bash
python3 site/build.py --package zoomies-1.0.fwsc --version 1.0
```

7. Publish the draft.

"Try the website with a release" on GitHub does step 6 for a release that's published: it checks the signature and gives you the site to look at. Putting *that* one
up on Vercel isn't set up yet: `tools/build_vercel.sh` never adds an installer. That's for when there's a tested release.

The number is `1.0`, then `1.1`: two digits at most in each part, and `-beta1` after it if it isn't finished.

## Taking it back

- **The website:** Instant Rollback on Vercel, or a `git revert`. Keep every words file: [how](VERCEL-LAUNCH.md#6-afterwards).
- **A release:** `gh release edit v1.0 --draft=true` hides it. Then put the site up without the installer. People who
  have it still have it, so say something.
- **A bad version never gets its number again.** Fix it and go up one.

## What each file is

| File | For | From |
| --- | --- | --- |
| `zoomies-1.0.fwsc` | **An FM-1** | GitHub, on a tag. `zoomies.fwsc` is the unsigned test build of a push |
| `zoomies-1.0.rfm1` | The RemoteFM1 app. Not an FM-1 | GitHub, on a tag. `./build.sh --rfm1` here |
| `app/build/emu/` | A browser: the instrument alone | `./build.sh --web` |
| `app/build/site/` | A browser: the website, with that in it | `python3 site/build.py` |
| `app/build/host/zoomies_host` | Tests | `./build.sh --host` |
