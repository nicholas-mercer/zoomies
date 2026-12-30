// SPDX-License-Identifier: GPL-3.0-only
// The website's sharing code (site/js) against Zoomies in the simulator, over the real protocol: what it says a file is, that it
// carries both ways, and that when something goes wrong it says so and changes nothing. The buttons are not pressed here; that is by hand.
//   ./build.sh --host && ./build.sh --web && python3 site/build.py && node tests/share_test.mjs
import { readFileSync, mkdirSync, rmSync } from "node:fs";
import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

const root = new URL("..", import.meta.url).pathname, site = `${root}app/build/site`;
const { look, looker, fileName, WHY, TOO_BIG, WHY_LINK, toLink, inLink, lookInLink, howItGoes, whoPlays } = await import(`${site}/js/look.js`);
const { Zoomies, notOurs, freeBox, whatNow } = await import(`${site}/js/carry.js`);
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
  const ears = new Set(), waiting = [], watching = new Set(), of = (t) => (t === "midimessage" ? ears : watching);
  const input = { state: "connected", addEventListener: (t, f) => of(t).add(f), removeEventListener: (t, f) => of(t).delete(f) };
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
    unplug() { input.state = output.state = "disconnected"; for (const f of watching) f(); },
    plug() { input.state = output.state = "connected"; for (const f of watching) f(); } };
}
const wrong = async (f) => { try { await f(); return ""; } catch (e) { return e.code || `a ${e.name}: ${e.message}`; } };
const sealed = (b) => { const c = crc32(b); return Uint8Array.from([...b, c & 255, c >> 8 & 255, c >> 16 & 255, c >>> 24]); };

// what a file is
const slugs = JSON.parse(readFileSync(`${site}/examples/examples.json`)).map((e) => e.slug);
const ours = await Promise.all(slugs.map((s) => look(read(`${site}/examples/${s}.zoomies`))));
check("the examples open", ours.every((x) => x.ok), ours.map((x) => x.why));
check("each has a name and a vibe of its own", new Set(ours.map((x) => x.name)).size === 4 && new Set(ours.map((x) => x.vibe)).size === 4);
const cards = JSON.parse(readFileSync(`${site}/examples/examples.json`));
check("and the page calls them what they are", ours.every((x, i) => x.name === cards[i].name && cards[i].vibe.startsWith(x.vibe.split(",")[0])), ours.map((x) => `${x.name}, ${x.vibe}`));
check("a file name anyone can keep", ours.every((x) => /^[a-z]+-[a-z]+\.zoomies$/.test(fileName(x))), ours.map(fileName));
check("and they have today's ways of playing", ours.every((x) => x.bytes[4] === 2 && x.bytes[28] === 31));
const kept = Object.fromEntries(await Promise.all(["vibe5-caught", "vibe0-wandering"].map(async (n) => [n, await look(read(`${root}tests/fixtures/v1/${n}.zoomies`))])));
check("a TOY BOX from before is still one, of the earlier band", kept["vibe5-caught"].vibe === "TOY BOX" && kept["vibe5-caught"].engine === 0 && /earlier band/.test(whoPlays(kept["vibe5-caught"])));
check("caught, wandering, and caught but arranged are three things", new Set([{ caught: false }, { caught: true }, { caught: true, song: true }].map(howItGoes)).size === 3
  && !kept["vibe5-caught"].song && !kept["vibe0-wandering"].caught);
const mine = ours[2], b = mine.bytes, body = b.slice(0, 192);
const flip = b.slice(); flip[70] ^= 4;
const later = body.slice(); later[4] = 5;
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
await a.z.meet(hello);
check("it says which version it is and what it has", a.z.version === hello.appVersion && a.z.can.engines === 2 && a.z.can.vibes.length === 9 && a.z.can.vibes.includes("UNDER THE SOFA"), JSON.stringify(a.z.can));
const fresh = await a.z.playing();                        // (what it starts with: a tune of the new band)
check("the band's own tune says so, and in today's sound", fresh.engine === 1 && !fresh.earlier && whoPlays(fresh) === "Played by the new band.", whoPlays(fresh));
// the same tune as earlier looks had it, and in the ninth vibe: only the reader can tell them apart
const as = (looks, vibe) => { const x = fresh.bytes.slice(0, 192); x[8 + 22] = looks; x[4] = looks ? 4 : 3; if (vibe !== undefined) x[8 + 10] = vibe; return look(sealed(x)); };
const toy = await as(1, 5), sofa = await as(3, 8), folded = await as(2, 8), first = await as(0, 0);
check("TOY BOX and what took its place on the knob are never mixed up", toy.vibe === "TOY BOX" && sofa.vibe === "UNDER THE SOFA" && !sofa.earlier && !toy.earlier);
check("an earlier sound of a vibe says so", folded.earlier && first.earlier && /earlier sound of UNDER THE SOFA/.test(whoPlays(folded)));
check("TOY BOX in the look that put it off the shelf is refused where the vibe didn't exist yet", !(await as(1, 8)).ok);
// what an FM-1 can't have, as far as it says itself. Nothing of version numbers
check("nothing speaks against any of them here", [fresh, toy, sofa, mine].every((x) => a.z.cannot(x) === ""));
const old124 = Object.assign(Object.create(a.z), { can: { engines: 1, vibes: a.z.can.vibes.filter((v) => v !== "UNDER THE SOFA") } });
check("one with the earlier band alone: the new band's tune can't go there, an old one can", /new band/.test(old124.cannot(fresh)) && old124.cannot(mine) === "" && old124.cannot(kept["vibe5-caught"]) === "");
check("one without that vibe: it is named", /UNDER THE SOFA/.test(Object.assign(Object.create(a.z), { can: { engines: 2, vibes: old124.can.vibes } }).cannot(sofa)));
check("one that doesn't say: no claim", Object.assign(Object.create(a.z), { can: null }).cannot(sofa) === "");
{ // a list cut short proves nothing
  const m = fm1("meet"), all = await m.z.c.params(), h2 = await m.z.c.hello();
  m.z.c.params = async () => all.slice(0, 5);
  await m.z.meet(h2);
  check("a list of what it has that was cut short is not believed", m.z.can === null && m.z.version === h2.appVersion);
  m.z.c.params = async () => all.filter((p) => p.id !== 6);
  await m.z.meet({ ...h2, params: all.length - 1 });
  check("a whole one without \"What plays\" is from before the new band", m.z.can.engines === 1);
  m.stop();
}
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
// a creation that arrived though nobody said so, one that didn't, and one nobody can tell
const deaf = (from) => { long = 0; a.output.hears = (d) => { long += d.length > 100; return true; }; a.output.answers = () => !(long && n++ >= from); n = 0; };
const hearing = () => { a.output.hears = a.output.answers = () => true; };
deaf(1);                                                  // (it hears everything; from the commit on it says nothing)
check("everything went out and no answer came: not known, and never called unchanged", await wrong(() => a.z.pack(9, mine, null)) === "unsure" && !/Nothing was changed/.test(whatNow("unsure", true)));
hearing();
check("it had arrived", same((await a.z.boxes())[9].bytes, b));
check("sending it again blindly: the box isn't as it was, so nothing is done", await wrong(() => a.z.pack(9, ours[0], null)) === "changed");
deaf(1);
check("the same for what plays", await wrong(() => a.z.play(ours[0])) === "unsure");
hearing();
{ // the last message never gets there, twice: it can still be asked, and says the box is as it was
  let after = 0;
  a.output.hears = (d) => { if (d.length > 100) { after = 1; return true; } return !(after && after++ <= 2); };
  check("the last message lost: the box is as it was, and it says so", await wrong(() => a.z.pack(10, mine, null)) === "asis" && (hearing(), (await a.z.boxes())[10] === null));
}
hearing();
{ // the tune moves on between its checksum and its bytes
  const read = a.z.c.read.bind(a.z.c);
  let k = 0;
  const { CompanionError } = await import(`${site}/companion/companion.js`);
  a.z.c.read = async (i) => { if (k++ < 2) throw new CompanionError("failed", "read: the CRC-32 differs from the FM-1's"); return read(i); };
  check("a tune that moved on while it was read is read again", (await a.z.playing()).ok && k === 3);
  a.z.c.read = async () => { throw new CompanionError("failed", "read: the CRC-32 differs from the FM-1's"); };
  check("and not for ever", await wrong(() => a.z.playing()) === "unread");
  a.z.c.read = async (i) => (i === 5 ? sealed(later) : read(i));       // (box 5, from a Zoomies after this page)
  const list = await a.z.boxes();
  check("one box this page can't read costs none of the others, and can be kept whole", !list[4].ok && same(list[4].bytes, sealed(later)) && list[8].ok && fileName(list[4]) === "not-readable-here.zoomies");
  a.z.c.read = read;
  const files = a.z.c.files.bind(a.z.c);
  a.z.c.files = async () => (await files()).map((f) => (f.index ? { ...f, size: 0, flags: 1 | 8 } : f));     // (app_file(), with boxes of a later Zoomies)
  check("boxes from a later Zoomies are not called empty", await wrong(() => a.z.boxes()) === "later");
  a.z.c.files = files;
}
check("the box to offer: the first empty one, and none when all are full", freeBox([1, null, null]) === 1 && freeBox(new Array(16).fill(mine)) === -1);
check("every way it can go wrong has something to say", ["gone", "silent", "busy", "unsure", "unread", "failed", "asis", "changed", "later"].every((c) => typeof whatNow(c, true) === "string" && typeof whatNow(c, false) === "string"));
{ // out while the last message was on its way
  const u = fm1("unplugged");
  let far = 0;
  u.output.hears = (d) => { if (d.length > 100) far = 1; else if (far && far++) { setTimeout(() => u.unplug(), 50); return false; } return true; };
  check("the cable pulled as it was being kept: not known", await wrong(() => u.z.pack(2, mine, null)) === "unsure");
  u.plug();
  check("in again, and maybe another one: it has to be connected anew", u.z.gone && await wrong(() => u.z.pack(3, mine, null)) === "gone");
  u.stop();
}
a.output.hears = () => { a.unplug(); return false; };
check("the cable pulled: gone, and no waiting for ever", await wrong(() => a.z.playing()) === "gone" && await wrong(() => a.z.boxes()) === "gone");
a.stop();
console.log(fails ? `the website's sharing: ${fails} FAILED` : "the website's sharing: whole, or not at all");
process.exit(fails ? 1 : 0);
