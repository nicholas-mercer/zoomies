// SPDX-License-Identifier: GPL-3.0-only
// The website's sharing code (site/js) against Zoomies in the simulator, over the real protocol: what it says a file is, that it
// carries both ways, and that when something goes wrong it says so and changes nothing. The buttons are not pressed here; that is by hand.
//   ./build.sh --host && ./build.sh --web && python3 site/build.py && node tests/share_test.mjs
import { readFileSync, mkdirSync, rmSync } from "node:fs";
import { spawn } from "node:child_process";
import { createInterface } from "node:readline";

const root = new URL("..", import.meta.url).pathname, site = `${root}app/build/site`;
const { look, looker, fileName, WHY, TOO_BIG, WHY_LINK, toLink, inLink, lookInLink, howItGoes } = await import(`${site}/js/look.js`);
const { Zoomies, notOurs, freeBox, whatNow } = await import(`${site}/js/carry.js`);
const { crc32, frame, decode, FILES } = await import(`${site}/companion/companion.js`);
const { zip, unzip } = await import(`${site}/companion/zip.js`);
const { soundOf, toText, soundFileName, readSound, putOn, knobNames, readShelf, clipsOf, marks, named, knobList, LIMITS, KIND, MOST } = await import(`${site}/js/recipe.js`);
const read = (f) => new Uint8Array(readFileSync(f));
await looker(readFileSync(`${site}/emu/app.wasm`));

let fails = 0;
function check(what, ok, got = "") {
  console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${got}`}`);
  fails += !ok;
}
// a creation without where it is just now (tests/share_test.py still()): that moves while it plays, caught or not
const still = (x) => { const y = x.slice(0, -4); for (const i of [12, 13, 14, 15, 28, 38, 39, 40]) y[i] = 0; return y; };
const same = (a, b) => a && b && a.length === b.length && a.every((x, i) => x === b[i]);

/** one FM-1 in the simulator, as a Web MIDI port pair; lose(n): a filter on what it hears, to break things */
function fm1(name, flash) {
  const dir = `${root}app/build/share/js-${name}`;
  rmSync(dir, { recursive: true, force: true });
  mkdirSync(dir, { recursive: true });
  const p = spawn(`${root}app/build/host/zoomies_host`, ["--serve", dir], { stdio: ["pipe", "pipe", "inherit"], env: flash ? { ...process.env, FM1B_FLASH: flash } : process.env });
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
    hold(button, ms) { p.stdin.write(`buttons ${1 << BUTTONS.indexOf(`B_${button}`)}\nrun ${ms}\nbuttons 0\nrun 300\n`); },     // (a panel button, held: what a hand does)
    unplug() { input.state = output.state = "disconnected"; for (const f of watching) f(); },
    plug() { input.state = output.state = "connected"; for (const f of watching) f(); } };
}
// the simulator's names for the panel, from the board's own header, as tests/share_test.py reads them
const BUTTONS = /enum\s*\{([^}]*\bB_OCTDN\b[^}]*)\}/.exec(readFileSync(`${root}base/include/plat.h`, "utf8"))[1].replace(/\/\*[^]*?\*\//g, "").split(",").map((x) => x.trim().split("=")[0].trim());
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
check("and they are of today's engine", ours.every((x) => x.engine === 3 && x.bytes.length === 250));
check("caught, wandering, and caught but arranged are three things", new Set([{ caught: false }, { caught: true }, { caught: true, song: true }].map(howItGoes)).size === 3);
const mine = ours[2], b = mine.bytes, body = b.slice(0, -4);
const flip = b.slice(); flip[70] ^= 4;
const later = body.slice(); later[4] = 6;
const older = read(`${root}tests/fixtures/v1/vibe5-caught.zoomies`);          // (as 1.1.0-beta1 wrote it, and the last one before this too)
const junk = Uint8Array.from([...b.slice(0, 8), ...new Array(body.length - 8).fill(255)]);
for (const [what, data, why] of [["damaged", flip, WHY[4]], ["cut short", b.slice(0, 160), null], ["empty", new Uint8Array(), null],
  ["a short letter", new TextEncoder().encode("hello there"), WHY[2]],
  ["some other file", new TextEncoder().encode("MThd".padEnd(196, "x")), WHY[2]], ["from a later version", sealed(later), WHY[3]], ["from an earlier one", older, WHY[6]],
  ["nonsense, well sealed", sealed(junk), WHY[5]], ["far too big", new Uint8Array(4096), TOO_BIG]]) {
  const x = await look(data);
  check(`${what}: not opened, and says why`, !x.ok && x.why && (!why || x.why === why), x.why);
}

// the browser's instrument, asked what is playing before it has made a sound, as a quick press on the Play page does. The page's stand-ins for
// what a browser hasn't got (base/web/emu/worklet.js) answer "done" and write nothing, and it has to live with that
{
  const bare = (o) => new Proxy(o, { get: (t, k) => (k in t ? t[k] : () => 0) });
  const { instance: { exports: x } } = await WebAssembly.instantiate(readFileSync(`${site}/emu/app.wasm`), { wasi_snapshot_preview1: bare({ fd_prestat_get: () => 8 }), env: bare({}) });
  const ask = (body) => { const f = frame(FILES, body); new Uint8Array(x.memory.buffer, x.web_sx_in_buf(), f.length).set(f); x.web_sx_in(f.length); };
  const said = () => { const n = x.web_sx_out_len(); x.web_sx_out_clear(); return n; };
  x._initialize?.();
  x.web_boot();
  let sum = 0, bytes = 0, why = "";
  try {
    ask([2, 0, 0]);                                      // (its checksum, then its bytes: Companion.read())
    x.web_render(128);
    sum = said();
    ask([1, 0, 0, 0, 0, 0, 0, 0, 1]);
    x.web_render(128);
    bytes = said();
  } catch (e) { why = e.message; }
  check("in the browser, asked before its first sound: it answers, and plays on", sum > 0 && bytes > 250, why || `${sum}, ${bytes}`);
  // and given something before its first sound: one to play and one for box 3, as from the Play page
  const w = (await WebAssembly.instantiate(readFileSync(`${site}/emu/app.wasm`), { wasi_snapshot_preview1: bare({ fd_prestat_get: () => 8 }), env: bare({}) })).instance.exports;
  const p32 = (v) => [v & 255, v >> 8 & 255, v >> 16 & 255, v >>> 24], tell = (body) => { const f = frame(FILES, body); new Uint8Array(w.memory.buffer, w.web_sx_in_buf(), f.length).set(f); w.web_sx_in(f.length); };
  const give = (i, d) => { tell([3, i, 0, ...p32(d.length), ...p32(crc32(d))]); tell([4, i, 0, ...p32(0), ...d]); w.web_sx_out_clear(); tell([5, i, 0]);
    return decode(new Uint8Array(w.memory.buffer, w.web_sx_out_buf(), w.web_sx_out_len()).slice()).body[1]; };
  w._initialize?.();
  w.web_boot();
  const [one, two] = ours.map((o) => o.bytes);
  let said2 = [], stored = [], loud = 0;
  why = "";
  try {
    said2 = [give(0, one), give(3, two)];
    for (let k = 0; k < 700; k++) { w.web_render(128); loud = Math.max(loud, ...new Float32Array(w.memory.buffer, w.web_out_l(), 128)); }
    for (let o = 0; o < w.web_nobj(); o++) { const n = w.web_store_len(o); if (n > 0) stored.push(Buffer.from(new Uint8Array(w.memory.buffer, w.web_store(o), n).slice())); }
  } catch (e) { why = e.message; }
  check("given a creation and a box before its first sound: both taken, the box is in what the browser keeps, and it plays", String(said2) === "0,0" && loud > 0
    && stored.some((b) => b.includes(Buffer.from(two.slice(8, -4)))), why || `${said2}, ${loud}, ${stored.length}`);
}

// in a link
const PAGE = "https://ifitfitsitsits.cc/play/";
const hash = (l) => new URL(l).hash, link = toLink(b, PAGE);
check("a link has the whole file in it, and nothing else", link.startsWith(PAGE + "#z=") && /^[\w-]+$/.test(link.slice(PAGE.length + 3))
  && same((await lookInLink(hash(link))).bytes, b), link);
check("whatever else the page's address had is left out", toLink(b, PAGE + "?try=calm#keep") === link);
const [, before] = readFileSync(`${root}tests/fixtures/v1/links.txt`, "utf8").split("\n")[0].split(" ");
check("another # is no link of ours", !inLink("#keep") && !inLink("") && inLink(hash(link)));
const z = (bytes) => hash(toLink(bytes, PAGE)), h = hash(link);
for (const [what, l, why] of [["cut short", h.slice(0, 200), WHY_LINK[1]], ["cut by one", h.slice(0, -1), null], ["cut to a stump", h.slice(0, 8), null], ["nothing in it", "#z=", WHY_LINK[2]],
  ["one letter changed", h.slice(0, 90) + (h[90] === "A" ? "B" : "A") + h.slice(91), WHY_LINK[4]], ["words in it", "#z=hello there", WHY_LINK[2]],
  ["other letters", "#z=%F0%9F%90%88", WHY_LINK[2]], ["another file", z(new TextEncoder().encode("MThd".padEnd(196, "x"))), WHY_LINK[2]],
  ["from a later version", z(sealed(later)), WHY_LINK[3]], ["from an earlier one", hash(before), WHY_LINK[6]], ["nonsense, well sealed", z(sealed(junk)), WHY_LINK[5]],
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
check("it says which version it is and what it has", a.z.version === hello.appVersion && a.z.can.engines === 4 && a.z.can.vibes.length === 9 && a.z.can.vibes.includes("UNDER THE SOFA"), JSON.stringify(a.z.can));
const fresh = await a.z.playing();                        // (what it starts with)
check("what it starts with can be read", fresh.ok && fresh.engine === 3, fresh.why);
const as = (vibe) => { const x = fresh.bytes.slice(0, -4); x[8 + 10] = vibe; return look(sealed(x)); };
const toy = await as(5), sofa = await as(8);
check("each vibe goes by its own name, and one that doesn't exist is refused", toy.vibe === "TOY BOX" && sofa.vibe === "UNDER THE SOFA" && !(await as(9)).ok);
// what an FM-1 can't have, as far as it says itself. Nothing of version numbers
check("nothing speaks against any of them here", [fresh, toy, sofa, mine].every((x) => a.z.cannot(x) === ""));
const had = (engines, vibes) => Object.assign(Object.create(a.z), { can: { engines, vibes } }), but = a.z.can.vibes.filter((v) => v !== "UNDER THE SOFA");
check("one from before these patterns: none of ours can go there", [1, 2].every((n) => /newer Zoomies/.test(had(n, a.z.can.vibes).cannot(fresh)) && /newer Zoomies/.test(had(n, but).cannot(mine))));
check("one without that vibe: it is named", /UNDER THE SOFA/.test(had(4, but).cannot(sofa)) && had(4, but).cannot(toy) === "");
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
check("sixteen boxes, all empty, and it says it found none", boxes.length === 16 && boxes.every((x) => x === null) && a.z.found === "none", a.z.found);
await a.z.play(mine);
check("play: it is what is playing", same(still((await a.z.playing()).bytes), still(b)));
await a.z.pack(4, ours[0], null);
await a.z.pack(15, ours[1], null);
boxes = await a.z.boxes();
check("two in boxes, and what is playing carried on", boxes[4].name === ours[0].name && boxes[15].name === ours[1].name && same(still((await a.z.playing()).bytes), still(b)));
check("and now it says it can read them all", a.z.found === "all", a.z.found);
check("a box that is not as it was: nothing is put in it", await wrong(() => a.z.pack(4, mine, null)) === "changed"
  && await wrong(() => a.z.pack(5, mine, ours[0])) === "changed" && same((await a.z.boxes())[4].bytes, ours[0].bytes));
await a.z.pack(4, mine, ours[0]);
check("a full one replaced, knowingly", same((await a.z.boxes())[4].bytes, b));
const all = await unzip(zip((await a.z.boxes()).flatMap((x, k) => (x ? [{ name: `box-${k + 1}-${fileName(x)}`, data: x.bytes }] : []))));
check("every box in a zip, whole", all.length === 2 && (await Promise.all(all.map((x) => look(x.data)))).every((x) => x.ok) && same(all[0].data, b));

// when it goes wrong
check("something that is no creation: said no, nothing changed", await wrong(() => a.z.play({ bytes: flip })) === "failed"
  && await wrong(() => a.z.pack(4, { bytes: flip }, mine)) === "failed" && same(still((await a.z.playing()).bytes), still(b)) && same((await a.z.boxes())[4].bytes, b));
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
{ // flash with a box in it that the instrument can't read, and flash with boxes that are gone: made by tests/boxes_test.py's own rules, never an FM-1's
  const { spawnSync } = await import("node:child_process");
  const made = spawnSync("python3", [`${root}tests/boxes_test.py`, "make", `${root}app/build/share/js-flash`], { encoding: "utf8" });
  check("flash to try it with", made.status === 0, made.stderr);
  const from = (n) => fm1(`flash-${n}`, `${root}app/build/share/js-flash/${n}.img`);
  let o = from("odd");
  const list = await o.z.boxes();
  check("a box it can't read is neither empty nor a creation", o.z.found === "some" && list[4].odd && !list[4].ok && list[4].bytes.length === 239 && list[4].file === "box-05.unread" && list[0].ok && list[1] === null, o.z.found);
  check("it is never the box to offer", freeBox(list) === 1);
  check("and nothing goes over it", await wrong(() => o.z.pack(4, mine, list[4])) === "failed" && same((await o.z.boxes())[4].bytes, list[4].bytes));
  o.stop();
  for (const [n, code] of [["crc", "lost"], ["short", "lost"], ["newer", "later"]]) { o = from(n); check(`${n}: ${code}, not empty`, await wrong(() => o.z.boxes()) === code); o.stop(); }
}
check("the box to offer: the first empty one, and none when all are full", freeBox([1, null, null]) === 1 && freeBox(new Array(16).fill(mine)) === -1);
check("every way it can go wrong has something to say", ["gone", "silent", "busy", "unsure", "unread", "failed", "asis", "changed", "later", "lost"].every((c) => typeof whatNow(c, true) === "string" && typeof whatNow(c, false) === "string"));
{ // a sound recipe (site/js/recipe.js): the sound knobs of one creation on another in the same place, and nothing else of either
  const sofa = ours[slugs.indexOf("playful")], rain = ours[slugs.indexOf("calm")], r = await soundOf(sofa), names = await knobNames();
  const back = await readSound(toText(r)), bytes = (s) => new TextEncoder().encode(s), why = async (x) => (await readSound(typeof x === "string" ? x : bytes(JSON.stringify(x)))).why || "";
  check("a recipe is 28 knobs, a place and a name, and reads back as it was written", names.length === 28 && r.knobs.length === 28 && r.world.name === sofa.vibe && back.ok && JSON.stringify(back.sound) === JSON.stringify(r), back.why);
  check("the knobs are the sound's, in the instrument's own order, and the mischief isn't among them", names[0] === "BRIGHT" && names[27] === "PICKLES" && !names.includes("TANGLE"), names.join(" "));
  check("its file is small, and named for what it is", toText(r).length < 700 && soundFileName(r) === "fuzzy-toebeans.zoomies-sound", `${toText(r).length} ${soundFileName(r)}`);
  check("a whole creation is not taken for one", /whole creation/.test((await readSound(sofa.bytes)).why));
  check("nor is anything else", /isn't a Zoomies sound/.test(await why("hello")) && /isn't a Zoomies sound/.test(await why([1, 2])) && /isn't a Zoomies sound/.test(await why({ knobs: r.knobs })) && /isn't a Zoomies sound/.test((await readSound(Uint8Array.of(255, 254, 0))).why));
  check("too big is not read at all", /too big/.test(await why(" ".repeat(MOST + 1))));
  check("a newer kind says so, and one that is no kind is refused", /newer/.test(await why({ ...r, [KIND]: 2 })) && /not which kind/.test(await why({ ...r, [KIND]: "1" })) && /not which kind/.test(await why({ ...r, [KIND]: 0 })));
  check("a place this Zoomies doesn't have", /which place/.test(await why({ ...r, world: { id: 9 } })) && /which place/.test(await why({ ...r, world: { id: -1 } })) && /which place/.test(await why({ ...r, world: { id: 1.5 } })) && /which place/.test(await why({ ...r, world: "3 AM" })));
  check("too few knobs, too many, and one that is no knob's number", /28 knobs/.test(await why({ ...r, knobs: r.knobs.slice(1) })) && /newer/.test(await why({ ...r, knobs: [...r.knobs, 5] }))
    && (await Promise.all([101, -1, 2.5, "7", null].map((v) => why({ ...r, knobs: [v, ...r.knobs.slice(1)] })))).every((w) => /0 to 100/.test(w)));
  const odd = await readSound(bytes(JSON.stringify({ ...r, name: "<img src=x onerror=alert(1)>\u0000\n\u202e" + "A".repeat(99), by: 7, notes: "n".repeat(999), world: { id: r.world.id, name: "SOMEWHERE ELSE" }, extra: { deep: 1 }, constructor: 1 })));
  check("what a file says of itself is cut to size, stripped of what can't be drawn, and only ever text", odd.ok && odd.sound.name.length === 28 && !/[\u0000-\u001f\u202e]/.test(odd.sound.name) && odd.sound.by === "" && odd.sound.notes.length === 240, JSON.stringify(odd.sound));
  check("the place's name is the instrument's, not the file's", odd.ok && odd.sound.world.name === sofa.vibe);
  check("and what a recipe doesn't have goes no further", odd.ok && Object.keys(odd.sound).join() === Object.keys(r).join(), Object.keys(odd.sound || {}).join());

  const moved = { ...r, name: "MOVED", knobs: r.knobs.map((v, i) => (i % 3 ? v : (v + 37) % 101)) }, n = moved.knobs.filter((v, i) => v !== r.knobs[i]).length;
  const no = await putOn(rain, moved);
  check("a recipe from another place is not put on, and it says which two", !no.ok && no.why.includes(sofa.vibe) && no.why.includes(rain.vibe), no.why);
  const on = await putOn(sofa, moved), at = on.ok ? [...on.bytes].flatMap((b, i) => (b !== sofa.bytes[i] && i < on.bytes.length - 4 ? [i] : [])) : [];
  check("in the same place: the knobs that differ, by name, from what to what", on.ok && on.changes.length === n && on.changes[0].knob === "BRIGHT" && on.changes[0].from === r.knobs[0] && on.changes[0].to === moved.knobs[0], JSON.stringify(on.changes || on.why));
  check("the creation that comes of it differs in those bytes and its check sum, and in nothing else", on.ok && at.length === n && at.at(-1) - at[0] < 28 && on.bytes.length === sofa.bytes.length, at.join(" "));
  const then = on.ok && await look(on.bytes), again = then && then.ok && await soundOf(then);
  check("it opens as the same tune under the name the instrument gives that sound", again && on.becomes === then.name && then.name !== sofa.name && then.caught === sofa.caught && then.bpm === sofa.bpm && JSON.stringify(again.knobs) === JSON.stringify(moved.knobs));
  check("the recipe it already has changes nothing", (await putOn(sofa, r)).same === true);
  check("a recipe made before the place itself was changed says so", /been changed since/.test((await putOn(sofa, { ...moved, mark: "00000000" })).warn) && (await putOn(sofa, moved)).warn === "");

  // on an instrument, over the protocol: put on what plays there, the way the page does it
  await a.z.play(sofa);                                   // (caught: the tune stays as it is, so whatever differs is the sound)
  const was = await a.z.playing(), put = await putOn(was, moved);
  await a.z.play({ bytes: put.bytes, name: put.becomes });
  const now = await a.z.playing(), differ = [...still(now.bytes)].flatMap((b, i) => (b !== still(was.bytes)[i] ? [i] : []));
  check("the old way (a whole creation again), still there for an older Zoomies: those knobs, and not a note, a length, the seed, the tempo or the key", now.ok && differ.length === n && differ.every((i) => at.includes(i)) && JSON.stringify((await soundOf(now)).knobs) === JSON.stringify(moved.knobs), differ.join(" "));
  // HOME takes it back, as the card promises: the sound and the name it had. (What it can't bring back is which notes were your own: docs/contracts/sound-only.md)
  a.hold("HOME", 700);
  const undone = await a.z.playing();
  check("hold HOME after a sound was put on: the old sound is back, under its old name, with the same tune", BUTTONS.includes("B_HOME") && undone.ok && undone.name === was.name && undone.name !== now.name
    && String(still(undone.bytes)) === String(still(was.bytes)), `${undone.name}, was ${was.name}, with the sound ${now.name}`);
  await a.z.play({ bytes: put.bytes, name: put.becomes });  // (and on again, for what follows)
  { // only the sound (docs/contracts/sound-only.md): a sound note, made by the instrument's own code in the page, to the simulator over the real protocol. (Rings, yarn, a
    // hand on PAWS ON and the MIDI that goes out are tests/sound_only_test.py's: this is the page's half)
    const w = await a.z.playing(), mine = await soundOf(w), other = { ...mine, knobs: mine.knobs.map((v) => (v >= 50 ? v - 9 : v + 9)) }, p = await putOn(w, other);
    check("a Zoomies of this build says it takes a sound by itself", await a.z.canSound() === true);
    check("a sound note is 48 bytes, says what it is, and is made only for the sound it was drawn from", p.ok && p.ask.length === 48 && String.fromCharCode(...p.ask.slice(0, 4)) === "ZSND" && p.ask[8] === mine.world.id && p.ask[9] === 1
      && String([...p.ask.slice(16, 44)]) === String(other.knobs) && (await putOn(w, other, { keep: false })).ask[9] === 0, p.ok && [...p.ask].join(" "));
    let commits = 0;
    a.output.hears = (d) => { const m = decode(d); commits += !!m && m.cmd === FILES && m.body[0] === 5; return true; };
    check("sent, and it says it has it", await a.z.sound(p.ask) === true && commits === 1, commits);
    const on = await a.z.playing();
    check("what plays has those 28 knobs, and nothing else of it moved", String((await soundOf(on)).knobs) === String(other.knobs) && String(still(on.bytes).filter((_, i) => !(i >= 214 && i < 242))) === String(still(w.bytes).filter((_, i) => !(i >= 214 && i < 242))));
    check("the same note again is refused: the sound it was made against is not the one playing", await wrong(() => a.z.sound(p.ask)) === "failed" && String((await soundOf(await a.z.playing())).knobs) === String(other.knobs));
    a.hold("HOME", 700);
    const home = await a.z.playing();
    check("hold HOME: the sound from before, under its old name, and the tune as it was", String((await soundOf(home)).knobs) === String(mine.knobs) && home.name === w.name && String(still(home.bytes)) === String(still(w.bytes)), home.name);
    // no answer to the commit: it is not sent again, and looking says which it was
    const q = await putOn(home, other);
    commits = 0;
    a.output.answers = (d) => { const m = decode(d); return !(m && m.cmd === FILES && m.body[0] === 5); };
    const took = await a.z.sound(q.ask);
    a.output.answers = () => true;
    const after = await putOn(await a.z.playing(), other);
    check("the answer to a sound note lost: it says it doesn't know, and it was done once", took === false && after.ok && after.same, `${took} ${commits}`);
    // the note itself lost on the way: nothing changed, and looking says so
    a.hold("HOME", 700);
    const r2 = await a.z.playing(), q2 = await putOn(r2, other);
    a.output.hears = (d) => { const m = decode(d); return !(m && m.cmd === FILES && m.body[0] === 5); };
    const lost = await a.z.sound(q2.ask).catch((e) => e.code);
    a.output.hears = () => true;
    const asIs = await putOn(await a.z.playing(), other);
    check("the commit never got there: no yes, and what plays is as it was", lost !== true && asIs.ok && !asIs.same && String(asIs.now) === String(q2.now), String(lost));
    // one that doesn't say it can: never sent
    const old = a.z.soundOnly;
    a.z.soundOnly = false;
    let sent = 0;
    a.output.hears = () => { sent++; return true; };
    check("a Zoomies that doesn't say it takes a sound is not sent one", await wrong(() => a.z.sound(q2.ask)) === "old" && sent === 0, sent);
    a.output.hears = () => true;
    a.z.soundOnly = old;
    // the sound that was put on is what a saved or shared creation has, and what comes back when it is opened again by this same build
    a.output.hears = a.output.answers = () => true;
    const cur = await a.z.playing(), o3 = await putOn(cur, other);
    if (!o3.same) await a.z.sound(o3.ask);
    const kept = await a.z.playing(), linked = await lookInLink(hash(toLink(kept.bytes, PAGE))), filed = await look(kept.bytes);
    check("a creation shared as a link or a file after a sound was put on has those knobs", linked.ok && filed.ok && String((await soundOf(linked)).knobs) === String(other.knobs) && String((await soundOf(filed)).knobs) === String(other.knobs), linked.why || filed.why);
    await a.z.pack(7, kept, (await a.z.boxes())[7]);
    const boxed = (await a.z.boxes())[7];
    check("saved to a box, it is that creation with that sound", boxed && boxed.ok && String((await soundOf(boxed)).knobs) === String(other.knobs) && String(still(boxed.bytes)) === String(still(kept.bytes)));
    await a.z.play(rain);
    await a.z.play(boxed);
    check("opened again from the box on the same Zoomies: the sound is back with it", String((await soundOf(await a.z.playing())).knobs) === String(other.knobs));
    // a sound's own words: a name, who made it, notes. Optional, cut to size, one line, text only, and never the creation's name unless the player types it
    const own = named(await soundOf(kept), { name: "  <script>alert(1)</script>\n\u0007" + "N".repeat(40), by: "\u202eSam\t of\r\nthe <b>Sofa</b>" + "x".repeat(60), notes: "a\u0000b\u2028c " + "n".repeat(400) });
    check("a name, a maker and notes of the player's own: cut to 28, 40 and 240, one line, nothing a screen can't draw", own.name.length === LIMITS.name && own.by.length === LIMITS.by && own.notes.length === LIMITS.notes && LIMITS.name === 28 && LIMITS.by === 40 && LIMITS.notes === 240
      && !/[\u0000-\u001f\u007f-\u009f\u2028\u202e]/.test(own.name + own.by + own.notes) && own.by.startsWith("Sam of the <b>Sofa</b>"), JSON.stringify(own));
    const again = await readSound(toText(own));
    check("written and read back, the words and the 28 knobs are the same, and it is still only a recipe", again.ok && JSON.stringify(again.sound) === JSON.stringify(own) && Object.keys(again.sound).join() === Object.keys(await soundOf(kept)).join());
    check("with no words it is A SOUND, not the creation's name, and says nothing of who made it", named(await soundOf(kept)).name === "A SOUND" && named(await soundOf(kept)).by === "" && named(await soundOf(kept), { name: 7, by: {}, notes: [] }).notes === "" && kept.name !== "A SOUND");
    check("words that aren't words are nothing, and the knobs can't be changed through them", String(named(await soundOf(kept), { name: "X", knobs: [1], world: { id: 0 } }).knobs) === String(other.knobs) && named(await soundOf(kept), { world: { id: 0 } }).world.id === (await soundOf(kept)).world.id);
    const list = await knobList(own);
    check("all 28 numbers can be looked at, each under the instrument's own name for it", list.length === 28 && list[0].knob === "BRIGHT" && list[27].knob === "PICKLES" && list.every((k, i) => k.at === other.knobs[i]));
    check("what a refusal tells the player is that nothing changed", /Nothing was changed/.test(whatNow("old", true)) && /Nothing was changed/.test(whatNow("failed", true)));
  }
  // why a whole creation won't do: it is the only other way to carry a sound, and it brings its own tune
  await a.z.play(rain);
  const gone = await a.z.playing();
  check("a whole creation opened instead brings its own notes and its own place", gone.vibe !== was.vibe && still(gone.bytes).filter((b, i) => b !== still(was.bytes)[i]).length > 28);
  const shelf = JSON.parse(readFileSync(`${site}/sounds/shelf.json`));
  const sketches = await Promise.all(shelf.map((s) => readSound(read(`${site}/sounds/${s.file}`))));
  // two were listened to and kept; three are examples that show one thing (docs/contracts/sound-only.md), and nobody has listened to those
  const kept2 = shelf.filter((s) => s.listened === true), shown = shelf.filter((s) => s.listened !== true), fitsOf = async (s) => (await Promise.all(ours.map((o) => putOn(o, s.sound)))).filter((p) => p.ok && !p.same).length;
  check("the sketches on the shelf open, the two kept ones say they were made by numbers and listened to afterwards, and each fits at least one of the examples", shelf.length === 5 && kept2.length === 2 && sketches.every((s) => s.ok && /made by numbers\./.test(s.sound.notes))
    && sketches.slice(0, 2).every((s) => /Listened to afterwards, and kept/.test(s.sound.notes)) && kept2.every((s) => s.heard && s.licence) && (await Promise.all(sketches.map(fitsOf))).every((k) => k >= 1));
  check("the three that show one thing say nobody has listened, in the list and in the file, and carry no word of who heard them", shown.length === 3 && shown.every((s) => s.listened === false && !("heard" in s) && /Nobody has listened to it yet/.test(s.notes) && s.licence === "CC0-1.0")
    && sketches.slice(2).every((s) => /Nobody has listened to it yet/.test(s.sound.notes) && !/kept/i.test(s.sound.notes)));
  {
    // each is one of our own examples with only the knobs it names moved: found by putting it on every example and counting what differs
    const names = (await knobList(sketches[0].sound)).map((k) => k.knob);
    const near = await Promise.all(shown.map(async (s, i) => {
      const snd = sketches[2 + i].sound, from = [];
      for (const o of ours) { const base = await soundOf(o); if (base.world.id === snd.world.id) from.push(names.filter((_, k) => base.knobs[k] !== snd.knobs[k])); }
      return from.some((d) => d.length === s.moves.length && d.every((k) => s.moves.includes(k)));
    }));
    check("each of the three is one of our examples with only the knobs it names moved: one or two of them", near.every(Boolean) && shown.every((s) => s.moves.length >= 1 && s.moves.length <= 2 && s.teaches.length > 40 && s.teaches.length <= 300 && s.example), JSON.stringify(near));
  }
  // what the shelf says of a sound, and the clips made ahead of time (site/js/recipe.js readShelf, clipsOf: the page and site/make_sounds.mjs both go through these)
  const onShelf = readShelf(shelf);
  check("each says what it is meant to be and where it came from, and is called listened only with who listened, to what, and when", onShelf.length === 5 && onShelf.every((s) => s.intent && s.source && s.licence === "CC0-1.0") && onShelf.filter((s) => s.listened).length === 2
    && onShelf.every((s) => s.listened ? /^The owner of Zoomies, to the two clips on this card, \d+ \w+ \d{4}/.test(s.heard) && !s.teaches : s.heard === "" && s.teaches && s.moves.length && s.example), JSON.stringify(onShelf));
  check("what an example says it shows is cut to size and kept as text, and the knobs it names can only be knob names", (() => { const o = readShelf([{ file: "a.zoomies-sound", teaches: "<i>x</i>\u202e" + "y".repeat(999), moves: ["SOFT", "<b>", 7, "soft", "A", "ROOMY", "ECHO", "SPEED", "AMOUNT"], example: "z".repeat(99) }])[0];
    return o.teaches.length === 300 && o.teaches.startsWith("<i>x</i>") && !/\u202e/.test(o.teaches) && o.moves.join() === "SOFT,ROOMY,ECHO,SPEED" && o.example.length === 28 && o.listened === false; })());
  check("the same entries without those words would not be called listened", readShelf(shelf.map(({ heard, ...s }) => s)).every((s) => s.listened === false));
  const odds = readShelf([{ file: "a-b.zoomies-sound", name: "<img src=x onerror=alert(1)>", world: "A\u202eB\nC", by: "x".repeat(99), intent: "<b>bold</b>\u0000", listened: true }, { file: "../up.zoomies-sound" }, { file: "HTTP://x/y.zoomies-sound" }, null, "x",
    { file: "c.zoomies-sound", listened: true, heard: "Sam, on an FM-1's own speaker" }, { file: "d.zoomies-sound", listened: "yes", heard: "somebody" }]);
  check("a shelf's words are cut to size and kept as text; a file name that could be an address is not offered", odds.length === 3 && odds[0].name === "<img src=x onerror=alert(1)>" && odds[0].world === "A B C" && odds[0].by.length === 40 && odds[0].intent === "<b>bold</b>", JSON.stringify(odds));
  check("listened is only true with who heard it and on what: not on a bare yes, and not on a word that isn't true", odds[0].listened === false && odds[1].listened === true && /Sam/.test(odds[1].heard) && odds[2].listened === false, JSON.stringify(odds.map((s) => s.listened)));
  check("more than twelve are not offered", readShelf(Array.from({ length: 30 }, (_, i) => ({ file: `s${i}.zoomies-sound` }))).length === 12);
  const previews = JSON.parse(readFileSync(`${site}/sounds/previews/previews.json`)), soft = sketches[0].sound, f = shelf[0].file, is = await marks(), mine = previews.clips[f];
  const fresh = await clipsOf(soft, f, previews), each = await Promise.all(shelf.map((s, i) => clipsOf(sketches[i].sound, s.file, previews)));
  check("the three that nobody has listened to have no clips made ahead of time: there is nothing to play but the instrument itself", each.slice(2).every((c) => c === null) && Object.keys(previews.clips).length === 2);
  check("every kept sketch has two clips of its own numbers, in its place as it is now, by this engine; and the files are there", each.slice(0, 2).every((c) => c && !c.stale && /^[a-z0-9-]+\.before\.m4a$/.test(c.before) && /^[a-z0-9-]+\.after\.m4a$/.test(c.after)
    && c.seconds > 5 && c.seconds < 30 && [c.before, c.after].every((n) => { const b = read(`${site}/sounds/previews/${n}`); return b.length > 20000 && b.length < 400000 && String.fromCharCode(...b.slice(4, 8)) === "ftyp"; })), JSON.stringify(each));
  check("the clips are small enough to be in the repository: under a megabyte in all", Object.values(previews.clips).flatMap((c) => [c.before, c.after]).reduce((n, x) => n + read(`${site}/sounds/previews/${x}`).length, 0) < 1000000);
  const stale = async (p, s = soft) => (await clipsOf(s, f, p))?.stale === true;
  check("clips made of other numbers, of the place before it was changed, of another place or by another engine are stale, and never played",
    fresh && !fresh.stale && await stale(previews, { ...soft, knobs: soft.knobs.with(0, soft.knobs[0] ^ 1) }) && await stale({ ...previews, clips: { [f]: { ...mine, mark: "00000000" } } })
    && await stale({ ...previews, engine: is.engine + 1 }) && await stale({ ...previews, clips: { [f]: { ...mine, world: mine.world + 1 } } }) && mine.mark === is.marks[mine.world]);
  check("a sound with no clips has none, and a clip's name can only be one of ours", await clipsOf(soft, "other.zoomies-sound", previews) === null && await clipsOf(soft, f, null) === null && await clipsOf(soft, "constructor", { clips: {} }) === null
    && await clipsOf(soft, f, { ...previews, clips: { [f]: { ...mine, after: "https://example.com/x.after.m4a" } } }) === null && await clipsOf(soft, f, { ...previews, clips: { [f]: { ...mine, before: "../x.before.m4a" } } }) === null);
}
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
