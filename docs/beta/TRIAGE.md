# From a report to a case

For whoever answers. The aim is something that goes wrong again when you want it to.

1. **Say thanks, and ask for one thing at most.** Usually the creation, or the exact words on the page.
2. **Is anything lost, or won't it start?** That goes first. Ask them to leave it on and save what they can: "Save every box".
   A crossed-out box, or "can't be read": ask for "Save its bytes" too, and that they hold no key in SAVE. [What it means](../box-integrity/README.md).
3. **Which build?**
   - *Browser:* always what `main` was at that time. The live commit is in `/licences/SOURCES.txt` on the site, and `git log` has the rest.
   - *FM-1:* the version the Play page says. `DEV` is a test build and can't say which one. Ask where it came from.
4. **Make it happen** in the first place on this list where it does:
   - *Their session.* Save "Copy session" as `case.txt`, then `./build.sh --host && mkdir -p app/build/case && app/build/host/zoomies_host case.txt app/build/case`. It starts from an empty Zoomies, so a report about something that was already there needs their creation too.
   - *Their creation.* Open the link on a local site (`python3 site/build.py`), in a fresh browser profile. **Never in the browser you keep your own boxes in.**
   - *Their steps,* in the same browser.
   - *An FM-1,* only if none of those do it, and back up its boxes first.
5. **Make it small.** Take steps away until it stops happening.
6. **Write the test first:** a script in `app/tests/`, or a check in `tests/play_test.mjs` (what the page says), `tests/share_test.mjs` (files, links, USB), `tests/save_test.c` (the format). See it fail before you fix anything.
7. **Write it down in your own words.** No names or messages from people in a public issue.

## Whose is it?

| It's probably | If | And not if | First thing to ask |
| --- | --- | --- | --- |
| **The browser** | Another browser is fine with the same creation. Crackles come with a high "% of this computer's time" | An FM-1 does the same | Does another browser do it? |
| **The way between** (USB, MIDI) | "stopped answering", "disconnected", "didn't say whether it has it", or nothing is found | "Save every box" works twice in a row | What else is open, and which cable? |
| **Keeping** (flash, browser storage) | It was right until off and on, or a reload. "Not saved", or "This browser isn't saving what you make" | It's wrong before you switch off | A private window? Which memory chip? |
| **The file** | One creation does it everywhere | A fresh tune does it too | The link or the file itself |
| **The music** | It works as made, and they don't like it, or didn't expect it | There's a click, a dropout or a stuck note: that's a fault | Which place, and what were they hoping for? |
| **The words** | They did something reasonable and it wasn't that | | What did they think it would do? |

- "It may have arrived all the same" isn't a fault. The answer got lost, and the page doesn't guess. Look in the box.
- "It changed after I kept it" is often a creation that wasn't caught: the card says "Still wandering". Look before you search for a bug.
- A simulator or a made-up FM-1 in a test proves what our code does with an answer. It doesn't prove what a cable or a chip does. Write which one you used.
