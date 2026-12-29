# Being found

How a search engine sees <https://ifitfitsitsits.cc/>, and what only its owner can do about it. Checked 29 December 2026.

Nobody can promise a place in the results. The site is a day old and nothing links to it, and links from places FM-1 owners already read will do more than anything on this page:
[BETA-PLAN.md](BETA-PLAN.md).

## What people look for

A few searches from the US, not a measurement:

- **FM-1 firmware:** pages say "custom firmware", "alt firmware", "free firmware" and "open firmware", and write M-VAVE as Mvave, M-Vave or M-Wave. The site says "firmware for the M-VAVE FM-1" plainly
  where it's true, and doesn't list spellings.
- **"Zoomies" alone** means what a dog does after a bath. That's fair. "Zoomies synth" or "Zoomies FM-1" is what we can hope to be found for.
- **"If it fits, it sits"** is a well-known cat meme. Another reason it stays in the footer.
- **Zoomy** is somebody else's FM-1 drum machine. One letter away: say "Zoomies, the one with the cats".

## What the site does

`site/build.py` makes all of it, and `tests/site_test.py` stops the build when it goes wrong.

| | |
| --- | --- |
| Words | A title and description for each page, all different. The front page and Play say in plain text that this is a generative synth, and that the FM-1 version is untested |
| One address | `https://ifitfitsitsits.cc/…/`. `http`, `www` and a missing slash lead there with a 308, and keep `?try=calm`. The canonical link says the same |
| `sitemap.xml` | The six pages. No dates: the host's copy of the history is too short to know them, and Google only uses dates it can trust |
| `robots.txt` | Closes nothing. A page behind it couldn't be opened to see that it says `noindex` |
| Kept out | The instrument's own frame, words, licences, examples and other parts, by `X-Robots-Tag`. The same for every `*.vercel.app` copy. **That isn't a lock:** Vercel's sign-in is what keeps previews private |
| Missing pages | A real 404, with a way back |
| The card | 1200 × 630, from the front page's own drawing |
| Icons | A `favicon.ico` and PNGs beside the SVG. Google's list of icon formats doesn't have SVG in it |
| Structured data | The site's name on the front page, and nothing else |

**Why not "software app" data?** It could be written correctly, but Google shows it only with a rating or a review, and there are none. The same goes for a release, a price list, an organization or a person.
Correct markup and markup that gets you something are two different things.

## For the owner, once this is live

Everything here needs your own accounts. Nothing has been sent.

1. **Look first.** <https://ifitfitsitsits.cc/sitemap.xml> and <https://ifitfitsitsits.cc/robots.txt> open.
2. **Google:** <https://search.google.com/search-console>, Add property, **Domain**, `ifitfitsitsits.cc`. It gives you a TXT record. Add that where the domain's DNS is, beside what's there, and leave it for good.
3. Under **Sitemaps**, submit `https://ifitfitsitsits.cc/sitemap.xml`.
4. Under **URL inspection**, one at a time, "Test live URL", then "Request indexing":
   - `https://ifitfitsitsits.cc/`
   - `https://ifitfitsitsits.cc/play/`
   - `https://ifitfitsitsits.cc/guide/`
   - `https://ifitfitsitsits.cc/install/`
   - `https://ifitfitsitsits.cc/creations/`
   - `https://ifitfitsitsits.cc/about/`
5. **Bing:** <https://www.bing.com/webmasters>. It can take the site over from Search Console, sitemap included.

**In a week or two:**

- **Pages:** the six are indexed. "Discovered, currently not indexed" on a new site usually means wait. "Excluded by noindex" on one of the six means something is wrong: tell us.
- **"Alternate page with proper canonical tag"** and "Page with redirect" are how it should be, for `www` and addresses without a slash.
- **Performance:** which words people came with. If they are ones the pages don't use, that's worth a change. If there are none yet, that's normal.
- **A `site:` search that finds nothing isn't proof of a problem.** URL inspection is.
- Core Web Vitals stays empty until enough people visit. The numbers in [V1.1-PASS.md](V1.1-PASS.md) are from one computer.

## After a deployment

```bash
curl -sSI https://ifitfitsitsits.cc/ | grep -i -E '^HTTP|robots'
```

`200`, and no robots line.

```bash
curl -sSI https://ifitfitsitsits.cc/no/such/page/ | grep -i -E '^HTTP|content-type'
```

`404` and `text/html`.

```bash
curl -sSI https://ifitfitsitsits.cc/emu/ | grep -i robots
```

`noindex`. Do the last one again with the project's own `.vercel.app` address and `/` after it: `noindex` there too. That rule follows Vercel's documentation, and only a deployment can prove it.
