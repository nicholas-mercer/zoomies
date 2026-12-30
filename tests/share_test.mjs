// SPDX-License-Identifier: GPL-3.0-only
// The website's sharing code (site/js) against Zoomies in the simulator, over the real protocol: what it says a file is, that it
// carries both ways, and that when something goes wrong it says so and changes nothing. The buttons are not pressed here; that is by hand.
//   ./build.sh --host && ./build.sh --web && python3 site/build.py && node tests/share_test.mjs
import { readFileSync, mkdirSync, rmSync } from "node:fs";
import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

const root = new URL("..", import.meta.url).pathname, site = `${root}app/build/site`;
const { look, looker, fileName, WHY, TOO_BIG, WHY_LINK, toLink, inLink, lookInLink, howItGoes } = await import(`${site}/js/look.js`);
const { Zoomies, notOurs } = await import(`${site}/js/carry.js`);
const { crc32 } = await import(`${site}/companion/companion.js`);
const { zip, unzip } = await import(`${site}/companion/zip.js`);
const read = (f) => new Uint8Array(readFileSync(f));
await looker(readFileSync(`${site}/emu/app.wasm`));

let fails = 0;
function check(what, ok, got = "") {
  console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${got}`}`);
  fails += !ok;
}
const same = (a, b) => a && b && a.length === b.length && a.every((x, i) => x === b[i]);

/** one FM-1 in the simulator, as a Web MIDI port pair; lose(n): a filter on what it hears, to break things */
function fm1(name) {
  const dir = `${root}app/build/share/js-${name}`;
  rmSync(dir, { recursive: true, force: true });
  mkdirSync(dir, { recursive: true });
  const p = spawn(`${root}app/build/host/zoomies_host`, ["--serve", dir], { stdio: ["pipe", "pipe", "inherit"] });
  const ears = new Set(), waiting = [];
  const input = { state: "connected", addEventListener: (t, f) => ears.add(f), removeEventListener: (t, f) => ears.delete(f) };
  const output = { state: "connected", hears: () => true, answers: () => true, send(d) {
    if (output.state !== "connected") throw new Error("disconnected");
    if (output.hears(d)) p.stdin.write(`sx ${Buffer.from(d).toString("hex").toUpperCase()}\nrun 20\n`);
  } };
  createInterface({ input: p.stdout }).on("line", (l) => {
    if (l.startsWith("sx ")) {
      const data = Uint8Array.from(Buffer.from(l.slice(3), "hex"));
      if (output.state === "connected" && output.answers(data)) for (const f of ears) f({ data });
    } else if (/^\s*(ok|fail)/i.test(l)) waiting.shift()?.(l);
  });
  p.stdin.write("run 600\n");
  const z = new Zoomies(input, output, "your FM-1", { timeout: 300, tries: 2 });
  return { z, input, output, stop: () => p.stdin.write("quit\n"),
    unplug() { input.state = output.state = "disconnected"; } };
}
const wrong = async (f) => { try { await f(); return ""; } catch (e) { return e.code || `a ${e.name}: ${e.message}`; } };
const sealed = (b) => { const c = crc32(b); return Uint8Array.from([...b, c & 255, c >> 8 & 255, c >> 16 & 255, c >>> 24]); };

// what a file is
const slugs = JSON.parse(readFileSync(`${site}/examples/examples.json`)).map((e) => e.slug);
const ours = await Promise.all(slugs.map((s) => look(read(`${site}/examples/${s}.zoomies`))));
check("the examples open", ours.every((x) => x.ok), ours.map((x) => x.why));
check("each has a name and a vibe of its own", new Set(ours.map((x) => x.name)).size === 4 && new Set(ours.map((x) => x.vibe)).size === 4);
check("a file name anyone can keep", ours.every((x) => /^[a-z]+-[a-z]+\.zoomies$/.test(fileName(x))), ours.map(fileName));
check("and they have today's ways of playing", ours.every((x) => x.bytes[4] === 2 && x.bytes[28] === 31));
const mine = ours[2], b = mine.bytes, body = b.slice(0, 192);
const flip = b.slice(); flip[70] ^= 4;
const later = body.slice(); later[4] = 3;
const ways = body.slice(); ways[4] = 2; ways[28] = 0x80;       // (a way of playing nobody has written yet)
const junk = Uint8Array.from([...b.slice(0, 8), ...new Array(184).fill(255)]); junk[4] = 1;     // (as 1.1.0-beta1 wrote them: no ways in it)
const junk2 = junk.slice(); junk2[4] = 2; junk2[28] = body[28];                                 // (as now, with ways it does know)
for (const [what, data, why] of [["damaged", flip, WHY[4]], ["cut short", b.slice(0, 160), null], ["empty", new Uint8Array(), null],
  ["a short letter", new TextEncoder().encode("hello there"), WHY[2]],
  ["some other file", new TextEncoder().encode("MThd".padEnd(196, "x")), WHY[2]], ["from a later version", sealed(later), WHY[3]], ["played in a later way", sealed(ways), WHY[3]],
  ["nonsense, well sealed", sealed(junk), WHY[5]], ["nonsense in today's format", sealed(junk2), WHY[5]], ["far too big", new Uint8Array(4096), TOO_BIG]]) {
  const x = await look(data);
  check(`${what}: not opened, and says why`, !x.ok && x.why && (!why || x.why === why), x.why);
}

// in a link
const PAGE = "https://ifitfitsitsits.cc/play/";
const hash = (l) => new URL(l).hash, link = toLink(b, PAGE);
check("a link has the whole file in it, and nothing else", link.startsWith(PAGE + "#z=") && /^[\w-]+$/.test(link.slice(PAGE.length + 3))
  && same((await lookInLink(hash(link))).bytes, b), link);
check("whatever else the page's address had is left out", toLink(b, PAGE + "?try=calm#keep") === link);
const old = readFileSync(`${root}tests/fixtures/v1/links.txt`, "utf8").trim().split("\n").map((l) => l.split(" "));
const opened = await Promise.all(old.map(([, l]) => lookInLink(hash(l))));
check("the links of v1.1.0-beta1's creations open, byte for byte", old.length === 12
  && old.every(([name, l], i) => opened[i].ok && same(opened[i].bytes, read(`${root}tests/fixtures/v1/${name}.zoomies`)) && toLink(opened[i].bytes, PAGE) === l));
check("a card says which are caught", old.every(([name], i) => !/^vibe/.test(name) || opened[i].caught === name.endsWith("caught"))
  && howItGoes({ caught: true }) !== howItGoes({ caught: false }));
check("another # is no link of ours", !inLink("#keep") && !inLink("") && inLink(hash(link)));
const z = (bytes) => hash(toLink(bytes, PAGE)), h = hash(link);
for (const [what, l, why] of [["cut short", h.slice(0, 200), WHY_LINK[1]], ["cut by one", h.slice(0, -1), null], ["cut to a stump", h.slice(0, 8), null], ["nothing in it", "#z=", WHY_LINK[2]],
  ["one letter changed", h.slice(0, 90) + (h[90] === "A" ? "B" : "A") + h.slice(91), WHY_LINK[4]], ["words in it", "#z=hello there", WHY_LINK[2]],
  ["other letters", "#z=%F0%9F%90%88", WHY_LINK[2]], ["another file", z(new TextEncoder().encode("MThd".padEnd(196, "x"))), WHY_LINK[2]],
  ["from a later version", z(sealed(later)), WHY_LINK[3]], ["played in a later way", z(sealed(ways)), WHY_LINK[3]], ["nonsense, well sealed", z(sealed(junk)), WHY_LINK[5]], ["nonsense in today's format", z(sealed(junk2)), WHY_LINK[5]],
  ["something behind it", h + "AAAA", null], ["far too long", "#z=" + "A".repeat(5e6), null]]) {
  const x = await lookInLink(l);
  check(`a link, ${what}: not opened, and says why`, !x.ok && x.why && !/undefined/.test(x.why) && (!why || x.why === why), x.why);
}
check("one with = at the end, as other tools write it, does", (await lookInLink(h + "==")).ok);

// there and back
const a = fm1("a");
const hello = await a.z.c.hello();
check("the simulator is ours", notOurs(hello) === "", notOurs(hello));
check("another firmware is not", /running Polly/.test(notOurs({ name: "Polly", services: ["files"] })));
let boxes = await a.z.boxes();
check("sixteen boxes, all empty", boxes.length === 16 && boxes.every((x) => x === null));
await a.z.play(mine);
check("play: it is what is playing", same((await a.z.playing()).bytes, b));
await a.z.pack(4, ours[0], null);
await a.z.pack(15, ours[1], null);
boxes = await a.z.boxes();
check("two in boxes, and what is playing carried on", boxes[4].name === ours[0].name && boxes[15].name === ours[1].name && same((await a.z.playing()).bytes, b));
check("a box that is not as it was: nothing is put in it", await wrong(() => a.z.pack(4, mine, null)) === "changed"
  && await wrong(() => a.z.pack(5, mine, ours[0])) === "changed" && same((await a.z.boxes())[4].bytes, ours[0].bytes));
await a.z.pack(4, mine, ours[0]);
check("a full one replaced, knowingly", same((await a.z.boxes())[4].bytes, b));
const all = await unzip(zip((await a.z.boxes()).flatMap((x, k) => (x ? [{ name: `box-${k + 1}-${fileName(x)}`, data: x.bytes }] : []))));
check("every box in a zip, whole", all.length === 2 && (await Promise.all(all.map((x) => look(x.data)))).every((x) => x.ok) && same(all[0].data, b));

// when it goes wrong
check("something that is no creation: said no, nothing changed", await wrong(() => a.z.play({ bytes: flip })) === "failed"
  && await wrong(() => a.z.pack(4, { bytes: flip }, mine)) === "failed" && same((await a.z.playing()).bytes, b) && same((await a.z.boxes())[4].bytes, b));
a.output.hears = (d) => d.length < 100;                  // the creation itself, the one long message, never gets there
check("cut off half way: it stopped answering, nothing changed", await wrong(() => a.z.pack(7, mine, null)) === "silent");
a.output.hears = () => true;
check("and the box is still empty", (await a.z.boxes())[7] === null);
await a.z.pack(7, mine, null);
check("asked again, it works", same((await a.z.boxes())[7].bytes, b));
// the answer to a commit lost: it was done all the same, and asking what is there now says so
let long = 0, n = 0;                                      // (answers since: to the creation itself, then to the commit)
a.output.hears = (d) => { long += d.length > 100; return true; };
a.output.answers = () => !(long && n++ === 1);
check("an answer lost on the way: it looks again, and is not fooled", await wrong(() => a.z.pack(8, mine, null)) === "" && n > 1);
a.output.answers = () => true;
check("it is there", same((await a.z.boxes())[8].bytes, b));
a.output.hears = () => { a.unplug(); return false; };
check("the cable pulled: gone, and no waiting for ever", await wrong(() => a.z.playing()) === "gone" && await wrong(() => a.z.boxes()) === "gone");
a.stop();
console.log(fails ? `the website's sharing: ${fails} FAILED` : "the website's sharing: whole, or not at all");
process.exit(fails ? 1 : 0);
