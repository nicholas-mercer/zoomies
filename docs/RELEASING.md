# Releasing

How the website goes up, how an FM-1 release is made, and how to take either back. Three things are kept apart on purpose:

| | Who sees it | How it changes |
| --- | --- | --- |
| **The website**, with the browser instrument | Everyone, at <https://ifitfitsitsits.cc/> | Every merge to `main` |
| **An FM-1 release** | Whoever installs it | A version tag, then a person publishing the draft |
| **The installer on the website** | Everyone | `release` in `site/site.toml`, in its own change, after the release is public |

So the browser version is often newer than the newest FM-1 release, and a change to the site can never change what people install.

## The website

```bash
./tests/run_site.sh
```

builds everything into `app/build/site` and tests it. That folder is the whole site: plain files, no server behind it. It works at the top of a domain or in a folder of one.

Vercel is the only publisher. It builds every push to `main` with `bash tools/build_vercel.sh`, from a bare checkout, with every tool pinned by checksum (`base/tools/toolchain.lock`, `base/uv.lock`); `vercel.json` has the settings. A failed build changes nothing: the old site stays. Other branches get a preview. GitHub Pages is off; leave it off so there aren't two copies. `/licences/SOURCES.txt` on the live site names the commit it was built from.

`site/site.toml` has what the build can't know:

| | |
| --- | --- |
| `base_url` | Its address, with a slash at the end. Only for canonical links, the sitemap, `robots.txt` and the social card |
| `repo_public` | `true` while anyone can open the repository. `false` and no page links to it |
| `release`, `release_sha256` | The FM-1 release the install page offers, and the SHA-256 of its `.fwsc`. Every build fetches that file from the public release and stops if a byte differs. Both empty: no installer |
| `source_archive` | `true` puts the source of the build on the site itself. Not needed while the repository is open |

**Three things stick to the address,** so it doesn't move:

- **Boxes in a browser** belong to one address. What somebody made at `localhost` or on a preview isn't at `ifitfitsitsits.cc`; "Save every box" and opening the files is the only way across.
- **Addresses compiled into the firmware:** the `# url:` line in `app/words.tsv` (where a screen reader's words are fetched) and `install` in `app/fm1.toml`.
- **Words files.** Each released firmware asks for its own file in `app/web/words/` by name, so one that was released can never be changed or deleted. When the words change, `./build.sh --web` adds a file; commit it. The build stops if one is missing or altered.

**For search engines:** one canonical address for each page, a sitemap of the pages people read, and the instrument's frame, words, licences and every `*.vercel.app` copy kept out by `X-Robots-Tag` (`vercel.json`). `tests/site_test.py` holds all of it.

## An FM-1 release

`.github/workflows/release.yml` builds with the Firmware Hub's shared builder (`zvenson/fm1-build@v1`), so the package carries a signed statement that GitHub built it from this source. Don't replace that with a home-made build job, and never upload or swap a release file by hand: the signature is for the exact bytes the workflow made.

"1.14.0-beta1" below stands for whatever the number is.

1. Bring `docs/RELEASE-NOTES.md` up to date: what changed for a player, and anything about saves. Merge, and wait for green.
2. Tag that commit: `git tag v1.14.0-beta1 && git push origin v1.14.0-beta1`.
3. GitHub builds, tests, signs and verifies it, and leaves a **draft**. Don't start from GitHub's "Create a new release" button: that publishes a release with no firmware in it, and the build then refuses to touch it.
4. **Install the draft's own `.fwsc` on an FM-1 and play it.** It is not the same file as a pull request's test build. Go through [the ten minutes](TESTING.md#ten-minutes-with-your-hands), and for anything that touches saving, pack a box, switch off and on, and open it.
5. Put the release notes in, and publish the draft.
6. On a branch, name it in `site/site.toml`: `release`, and `release_sha256` as the release's `SHA256SUMS` has it for the `.fwsc`. Look at the preview's install page, and merge. That puts the installer up.
7. Install it once more from the live page, as a stranger would.

"Try the website with a release" (`.github/workflows/site.yml`, run by hand) builds the site around any published release for you to look at. It publishes nothing.

**The number** is two or three parts of at most two digits, with `-beta1` after it while it is a beta. It becomes the package's identity: a release is `FM-1_6369XXYYZZ` (1.13.0 is `FM-1_6369011300`), and every test build is `FM-1_636900`. A beta and its finished version share an identity, so tell them apart by the version the Play page shows.

**Honest notes.** Say what was played on a real FM-1 and what wasn't, once, in the release notes, in plain words. Known limits that outlast a release live in [SUPPORT.md](SUPPORT.md).

## What each file is

| File | For | From |
| --- | --- | --- |
| `zoomies-1.14.0-beta1.fwsc` | **An FM-1** | GitHub, on a tag |
| `zoomies.fwsc` | An FM-1, as an unsigned test build | A pull request's "Test and build", or `./build.sh` |
| `zoomies-….rfm1` | The RemoteFM1 app. Not an FM-1 | GitHub, on a tag, or `./build.sh --rfm1` |
| `firmware.json` | Hubs and installers: what this package is (`base/docs/FIRMWARE-JSON.md`) | The build, from `app/fm1.toml` |
| `fmhub.json` | The Firmware Hub's card: text, picture, links. `tests/fmhub_test.py` checks it against their rules | Written by hand, in the repository's root |
| `app/build/site/` | A browser: the website with the instrument in it | `python3 site/build.py` |

## Taking it back

- **The website:** a `git revert` through a pull request, or Instant Rollback on Vercel for the deployment before this one. After a rollback, check that the newest firmware's words file is still served: an older deployment only has the words files that existed when it was built. If a revert would remove a file in `app/web/words/`, put it back first.
- **A release:** first put the last good `release` and `release_sha256` back in `site/site.toml` and merge. Once the installer no longer offers it, `gh release edit TAG --draft=true` hides it. In that order: the site can't be built while it names a release nobody can fetch. People who have it still have it, so say something.
- **A bad version never gets its number again.** Fix it and go up one.
