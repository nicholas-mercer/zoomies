# Putting the website up on Vercel

Vercel builds the website from the `main` branch and serves it at <https://ifitfitsitsits.cc/>. It's plain files: no server, functions or database.

**This puts up the website and the browser instrument. It doesn't make Zoomies ready for an FM-1.** The installer appears only when
`site/site.toml` names a published release: [how](PUBLISHING.md#a-release). It names none so far, and the install page says so. (An `.rfm1` file is for the RemoteFM1 app. It isn't an FM-1 package either.)

Checked against Vercel's documentation on 29 December 2026. It went live the same day. See [what was proved](#what-was-proved-and-where).

## 1. The settings

`vercel.json` sets the ones marked *, so they win over whatever the import page says.

| Setting | Value |
| --- | --- |
| Git repository | This one, private |
| Production branch | `main` |
| Framework Preset * | Other |
| Root Directory | `./`, the top of the repository. **Not `site/`** |
| Install Command * | None (empty, on purpose) |
| Build Command * | `bash tools/build_vercel.sh` |
| Output Directory * | `app/build/site` |
| Environment variables | None |
| Node.js version | Leave it. The build doesn't use Node |

`tools/build_vercel.sh` starts from a bare checkout, and stops with a line that says `STOPPED` if anything is missing.

| It needs | From |
| --- | --- |
| fm1-base and felucca-bsp | Public GitHub, at the commits this repository records |
| uv 0.13.1, Zig 0.17.0 | Their own sites, SHA-256 checked against `base/tools/toolchain.lock` |
| Python 3.13, Pillow 13.0.0 | uv; Pillow by its hash in `base/uv.lock` |
| fm1-reader, with its eSpeak NG voice | Public GitHub, by exact commit |
| The FM-1 release, if `site/site.toml` names one | This repository's public releases, by its SHA-256 |
| `xz`, FriBiDi | Vercel's image, or its package manager if they aren't there |

## 2. Get the source to `main`

> **This is done, and so are parts 3 and 4.** They're here for a new project. Since then **every merge to `main` publishes**: [Afterwards](#6-afterwards) is the part to read.

For a new project: merge before you import, because Vercel builds `main` the moment you do.

The launch commit went in that way on 29 December 2026, with the same author as the commits before it. That adds nothing new while the repository stays private, but the name and email are in the
history, so decide again before the repository ever opens.

Keep using an author GitHub knows. On Vercel's free plan a private repository only deploys commits whose author is the owner of the Vercel account, and Vercel finds that out through GitHub. The current one is linked to
a GitHub account.

Then, one at a time:

```bash
git push
```

```bash
gh pr create --base main --title "Zoomies v1 candidate and website" --body "The website, sharing, help and polish, and the Vercel build. Not tested on an FM-1."
```

Wait for "Test and build" to go green. Its `vercel` job runs the same build on Amazon Linux 2023, which is what Vercel's image is made from. If that one is red, stop there.
Then merge the pull request on GitHub with "Create a merge commit". Before Vercel is connected, that publishes nothing.

## 3. Import it into Vercel

1. On [vercel.com/new](https://vercel.com/new), choose your GitHub account. If the repository isn't listed, let Vercel's GitHub app see **this repository only**.
2. **Import** next to it.
3. Compare the page with the table above. The one to look at is Root Directory: the top, not `site`.
4. **Deploy.** The log should end with `the website: every door opens` and `build_vercel: done`.
5. Open the `.vercel.app` address it gives you, and look around. Don't make anything there you want to keep: see [boxes](#boxes-belong-to-an-address).
6. **Settings, Deployment Protection:** it should say **Standard Protection**. Previews then need your Vercel sign-in, and the real domain is open to everyone. If it says
   **All Deployments**, change it: that would put a sign-in page in front of the site, and in front of the words a screen reader asks for.

## 4. The domain

Your domain stays with whoever has it now, and so does its DNS.

1. **Settings, Domains, Add Existing:** `ifitfitsitsits.cc`.
2. Vercel offers `www` too, and suggests making it the main one. **Choose the other way round:** `www.ifitfitsitsits.cc` redirects to `ifitfitsitsits.cc`. If you miss it, add `www` by hand, press
   **Edit** on it, and set **Redirect to**.
3. Vercel shows a record for each. **Copy those exactly, from that page.** They're made for your project, so don't take them from a guide, this one included.
4. Where your DNS is managed, take a copy of what's there. Then add them. Remove only the records that send `ifitfitsitsits.cc` or `www` to some other website (A, AAAA, CNAME, or
   a registrar's "forwarding"). **Leave alone** anything for mail (MX, and TXT records for SPF, DKIM or DMARC) or verification. If there's a CAA record, it has to allow the certificate issuer Vercel names.
   Don't change the nameservers.
5. Wait until both say **Valid Configuration**. That can take minutes or hours. The certificate comes by itself after that.

## 5. Five minutes when it's up

In a private window, so that you see what a stranger sees:

- [ ] <https://ifitfitsitsits.cc/> opens with a padlock and no sign-in
- [ ] `/play/`, `/creations/`, `/guide/`, `/install/` and `/about/` open. `/play` becomes `/play/`
- [ ] `https://www.ifitfitsitsits.cc/play/?try=calm` ends up at `https://ifitfitsitsits.cc/play/?try=calm`
- [ ] **The words:** <https://ifitfitsitsits.cc/words/0c305c9e45.json> shows text starting `{"format":1,"words":[`
- [ ] `https://ifitfitsitsits.cc/words/0123456789.json` says "Nothing in this box" with a 404. It must not show the front page
- [ ] `/sitemap.xml` lists the six pages, and `/robots.txt` names it: [SEARCH-AND-DISCOVERY.md](SEARCH-AND-DISCOVERY.md)
- [ ] Play is silent until you switch it on. Then there's sound, and a knob changes it
- [ ] Open an example and cancel. Nothing changed
- [ ] Save to this computer, change something, open the file again. It's back
- [ ] Put something in a box, reload, switch on. Still there
- [ ] The install page offers the release `site/site.toml` names, or says there's nothing to install if it names none
- [ ] <https://ifitfitsitsits.cc/licences/SOURCES.txt> names the commit you merged

The words file by its bytes, and what it's served as:

```bash
curl -sS https://ifitfitsitsits.cc/words/0c305c9e45.json | shasum -a 256
```

It should be `0c305c9e45fbf4de99fd07ad027bd67ff2c3defd8768526ab74c9fad676a13e5`.

```bash
curl -sSI https://ifitfitsitsits.cc/words/0c305c9e45.json
```

Look for `200`, `content-type: application/json` and `access-control-allow-origin: *`. A `401` or a `text/html` there means the protection in step 3 is on. The words also say `x-robots-tag: noindex`, on purpose: they're for
instruments, not for finding.

### Three different things

| | Who can see it | What it says |
| --- | --- | --- |
| `ifitfitsitsits.cc` | Everyone | The website and the browser instrument are up |
| Previews (`…vercel.app`, one for each push to another branch) | You, signed in | How a change looks before it's merged |
| An FM-1 | Whoever installs a release | Being tested: [HARDWARE-TEST-TONIGHT.md](HARDWARE-TEST-TONIGHT.md). No release yet |

### Boxes belong to an address

A browser keeps boxes for each address separately. What you made at `localhost` or on a preview doesn't turn up at `ifitfitsitsits.cc`, and nothing moves or erases it. Before you make the real address
your main one:

1. At the old address, open Play and switch it on. **Save every box**, and **Save to this computer** for what's playing.
2. Unzip that.
3. At `https://ifitfitsitsits.cc/play/`, open each file and put it in a box.
4. Check them there before you clear anything at the old address.

## 6. Afterwards

**A push to `main` publishes.** Vercel builds every push to `main` and, if the build and its checks pass, puts it live. A failed build changes nothing: the old site stays. Any other branch gets a preview.
So merge to `main` only what you'd show people. Vercel is the only publisher: GitHub Pages is off, and no workflow here puts a site anywhere.

**Taking it back.** Two ways, and the first is quick but has a catch.

- **Right now:** on the project's page, **Instant Rollback**. On the free plan that's the deployment before this one only. **Then check the words address above.** An older deployment has only the words files
  that existed when it was built, so a newer firmware could lose its words. Vercel also stops publishing new pushes until you press **Manage** there and promote a deployment.
- **Properly:** undo the change in Git and let it build again: `git revert`, a pull request, merge. **If the revert would remove a file in `app/web/words/`, put it back first.** The build
  stops if one is missing from history or changed.

**Which build is live.** `/licences/SOURCES.txt` names the commit, and the exact version of every part. A build of the same commit has the same bytes, except that the four
pictures made on the way (the card, two icons and `favicon.ico`) can be packed differently by another machine's zlib. They look the same.

**Words files.** `app/web/words/` is the archive, and Git keeps it. There is one so far, because the words have never changed. When they do, `./build.sh --web` adds a file beside it. Commit it. The Vercel build stops
if you forget.

**The source.** The code isn't public, and About says so. For the parts by other people, `SOURCES.txt` gives the licence, public address and exact commit of each. To offer Zoomies' own without opening the repository, set
`source_archive = true` in `site/site.toml`: the site then carries the source of the very commit it was built from, and About links to it. It's off because it's a decision: `app/fm1.toml` has your name in it, and
several files link to the repository by its owner's name.

## What was proved, and where

| | Where | Result |
| --- | --- | --- |
| The build from nothing | This Mac: a new clone with every change in it, an empty home folder, no Homebrew or Python on the path, everything downloaded again | Works, about a minute. The site is byte for byte the local one, except for the commit in `SOURCES.txt` |
| Two versions of the words | The same clone, with a made-up second file (there is no real one) | Both on the site. Not committed, changed or deleted: the build stops |
| Addresses, file types, missing files | A small local server that follows `vercel.json` as Vercel documents it | As the list above |
| Play, save, open, cancel, boxes after a reload, the screen reader fetching its words | A throwaway Chrome, muted | Works |
| Reading the words from another address | The same Chrome | Allowed for `/words/`. On Vercel itself, for every file: it allows that for static files by default. They're public anyway |
| Amazon Linux | GitHub, on every push | Works |
| Vercel itself: its image, its addresses and headers, the domain, `www`, HTTPS | The live site, 29 December 2026 | Works. Every file is the one a clean build makes, except `SOURCES.txt` |
| Sound by ear, Safari, Firefox, a phone, an FM-1, USB | | **Not checked** |

## Still in the way

For an FM-1: the rest of the tests on the device, then a release. [PUBLISHING.md](PUBLISHING.md#a-release) has the steps, the installer included.

**What still points to you:** the author on every commit, the repository's owner, `app/fm1.toml` and the links to the repository, all behind the private repository for now; and possibly the domain's public registration record,
which is worth checking with your registrar. The website itself is searched for your name and username on every build, and the build stops if they're in it.
