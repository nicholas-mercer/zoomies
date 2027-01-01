// SPDX-License-Identifier: GPL-3.0-only
// The Play page's own buttons, pressed in a throwaway, muted Chrome, with an FM-1 made up in the page: no MIDI port of this computer is ever
// opened, as requestMIDIAccess is replaced before the page loads. What it checks is what a player is told, and that nothing is sent they didn't choose.
//   python3 site/build.py && node tests/play_test.mjs        (Node 22 and Chrome; CHROME=/path/to/it)
import { existsSync, mkdirSync, readFileSync, writeFileSync } from "node:fs";
import { serve, chrome, pause } from "../tools/measure_site.mjs";

const root = new URL("..", import.meta.url).pathname;
const where = process.env.CHROME || ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(existsSync);
if (!where) {
  if (process.env.CI) { console.log("the Play page's buttons: no Chrome to press them in"); process.exit(1); }
  console.log("the Play page's buttons: NOT TESTED, there is no Chrome here (CHROME=/path/to/it)");
  process.exit(0);
}
process.env.CHROME = where;
let fails = 0;
const check = (what, ok, got = "") => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${JSON.stringify(got)}`}`); fails += !ok; };

// the FM-1: base/docs/COMPANION.md's answers, from a list of files. window.fm says what it has and how it misbehaves; fm.wrote is what it kept
const FAKE = `window.fm = { version: "1.3.0-beta1", name: "Zoomies", engines: 4, sofa: true, files: new Array(17).fill(null), wrote: [], mute: null, no: false, sound: false, notes: [], took: 0, many: 1, deny: "", later: false, found: null, odd: 0 };
navigator.requestMIDIAccess = async () => {
  if (fm.deny) throw new DOMException("no", fm.deny);
  const C = await import("/companion/companion.js"), enc = (s) => [...new TextEncoder().encode(s), 0], p16 = (v) => [v & 255, v >> 8 & 255], p32 = (v) => [...p16(v), ...p16(v >>> 16)];
  const access = new EventTarget(); access.inputs = new Map(); access.outputs = new Map();
  const VIBES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", ...(fm.sofa ? ["UNDER THE SOFA"] : [])];
  const params = [...(fm.engines > 1 ? [{ id: 6, g: 0, name: "What plays", labels: ["the loop", "the living band", "nothing", "four patterns"].slice(0, fm.engines) }] : []), ...VIBES.map((name, i) => ({ id: 20 + i, g: 1, name, labels: [] }))];
  // fm.found: how it says it found its boxes (app/load.h), null: from before it did. fm.odd: a box it can't read
  for (let n = 0; n < fm.many; n++) {
    const input = new EventTarget(), output = new EventTarget();
    Object.assign(input, { id: "i" + n, name: "FM-1 " + n, state: "connected", open: async () => 0 });
    Object.assign(output, { id: "o" + n, name: "FM-1 " + n, state: "connected", open: async () => 0 });
    let coming = null;
    const answer = (m) => {
      const b = m.body, op = b[0], i = b[1] | b[2] << 8, f = fm.files[i];
      if (m.cmd === 0x60) return [1, ...p32(7), ...p16(256), ...p16(512), ...p16(17), ...p16(params.length), ...enc("FM-1_TEST"), ...enc(fm.name), ...enc(fm.version), ...enc(fm.sound ? "sound=1;" : "")];
      if (m.cmd === 0x62) {
        if (op === 2) return b[1] < 2 ? [2, 0, b[1], 2, ...enc(["The FM-1", "Highest load"][b[1]])] : [2, 1, b[1], 2];
        const p = params[i];
        if (op === 0) return p ? [0, 0, ...p16(i), ...p16(params.length), ...p16(p.id), p.labels.length ? 1 : 0, p.g, 1, ...p32(0), ...p32(1), ...p32(0), ...p16(p.labels.length), ...enc(p.name), 0] : [0, 1, ...p16(i), ...p16(params.length)];
        if (op === 1) return [1, 0, ...p16(i), 0, 0, p.labels.length, ...p.labels.flatMap(enc)];
        if (op === 3 && fm.found !== null && (b[1] | b[2] << 8) === 7) return [3, 0, 1, 7, 0, ...p32(fm.found)];
        if (op === 3) return [3, 2, 0];
        return [op, 4];
      }
      const ok = (...x) => [op, 0, ...p16(i), ...x];
      if (op === 0) return ok(...p16(17), 2, (fm.later && i) || (fm.odd && i === fm.odd) || (fm.found === 4 && i) ? 9 : 15, ...p32(f && !(fm.later && i) ? f.length : 0), ...p32(512), ...enc("f" + i));
      if (op === 1) { const at = b[3] | b[4] << 8; return ok(...p32(at), ...f.slice(at, at + 256)); }
      if (op === 2) return f ? ok(...p32(f.length), ...p32(C.crc32(f))) : [op, 2, ...p16(i)];
      if (op === 3) { coming = []; return ok(...p32(0)); }
      if (op === 4) { coming.push(...b.slice(7)); return ok(...p32(coming.length)); }
      if (op === 5) { if (!coming) return [op, 7, ...p16(i)]; const c = Uint8Array.from(coming); coming = null; if (fm.no) return [op, 6, ...p16(i)];
        if (String.fromCharCode(...c.slice(0, 4)) === "ZSND") {      // a sound note (docs/explore/CONTRACT.md): taken only by one that says it takes them, for this place, over the sound it names
          const f0 = fm.files[0], said = (c[12] | c[13] << 8 | c[14] << 16 | c[15] << 24) >>> 0;
          fm.notes.push([...c]);
          if (!fm.sound || i || c.length !== 48 || c[8] !== f0[18] || said !== C.crc32(f0.slice(214, 242))) return [op, 6, ...p16(i)];
          const n = f0.slice(), sum = (n.set(c.slice(16, 44), 214), C.crc32(n.slice(0, -4)));
          n.set([sum & 255, sum >> 8 & 255, sum >> 16 & 255, sum >>> 24], n.length - 4);
          fm.files[0] = n; fm.took++;
          return ok(...p32(c.length), ...p32(C.crc32(c)));
        }
        fm.files[i] = c; fm.wrote.push(i); return ok(...p32(c.length), ...p32(C.crc32(c))); }
    };
    output.send = (d) => {
      if (output.state !== "connected") throw new Error("gone");
      const m = C.decode(Uint8Array.from(d)); if (!m) return;
      const a = answer(m);
      if (fm.unplugAt === m.body[0] && m.cmd === 0x61) { fm.unplugAt = null; fm.unplug(); return; }
      if (fm.mute !== null && m.cmd === 0x61 && m.body[0] >= fm.mute) return;
      setTimeout(() => { if (input.state !== "connected") return; const e = new Event("midimessage"); e.data = C.frame(m.cmd, a); input.dispatchEvent(e); }, 1);
    };
    access.inputs.set("i" + n, input); access.outputs.set("o" + n, output);
    fm.unplug = () => { input.state = output.state = "disconnected"; for (const p of [input, output]) p.dispatchEvent(new Event("statechange")); access.dispatchEvent(new Event("statechange")); };
    fm.plug = () => { input.state = output.state = "connected"; for (const p of [input, output]) p.dispatchEvent(new Event("statechange")); access.dispatchEvent(new Event("statechange")); };
  }
  return access;
};`;
const server = await serve(`${root}app/build/site`), base = `http://127.0.0.1:${server.address().port}`, c = await chrome();
const file = (f) => readFileSync(`${root}${f}`), link = (b) => "#z=" + Buffer.from(b).toString("base64url");
const TOY = file("site/examples/playful.zoomies"), CALM = file("site/examples/calm.zoomies");
const { unzip } = await import(`${root}app/build/site/companion/zip.js`), { crc32 } = await import(`${root}app/build/site/companion/companion.js`);
let open = null;
// before: runs first in the page. everywhere: in the instrument's frame too
async function page(hash = "", before = "", everywhere = "") {
  if (open) await open.close();                          // (a tab behind another gets a timer a second, and every wait here is off)
  const t = open = await c.tab();
  await t.cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
  await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: `if (self === top) { ${FAKE} ${before} }` });
  if (everywhere) await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: everywhere });
  await t.cdp("Page.navigate", { url: `${base}/play/${hash}` });
  t.until = async (what, ms = 12000) => { for (const end = Date.now() + ms; Date.now() < end; await pause(25)) if (await t.run(`!!(${what})`).catch(() => false)) return true; return false; };
  t.text = (id) => t.run(`document.getElementById("${id}").innerText`);
  t.press = (sel) => t.run(`document.querySelector(${JSON.stringify(sel)}).click()`);
  t.quiet = async () => { if (!await t.until(`!document.getElementById("connect").disabled && !document.getElementById("file").disabled`)) check("it was done within twelve seconds", false, await t.text("said")); };
  t.give = (name, b) => t.run(`${name} = Uint8Array.from([${[...b]}]); 0`);
  t.usb = async () => { await t.press('input[value="fm1"]'); await t.press("#connect"); await pause(50); await t.quiet(); };
  t.box = async () => { await t.press('input[name="to"][value="box"]'); await pause(30); await t.quiet(); };
  t.inside = (js) => t.run(`((d) => { ${js} })(document.querySelector("#frame iframe").contentDocument)`);
  t.on = async () => {
    await t.until(`document.querySelector("#frame iframe").contentDocument.getElementById("go")`);
    await t.inside(`d.getElementById("go").click()`);
    return t.until(`!document.getElementById("off").disabled`);
  };
  t.choose = async (path) => {                           // the file picker's own way in, with a real file
    const { result } = await t.cdp("Runtime.evaluate", { expression: `document.getElementById("file")` });
    await t.cdp("DOM.setFileInputFiles", { files: [path], objectId: result.objectId });
    await pause(30); await t.quiet();
  };
  t.sound = async (path) => {
    const { result } = await t.cdp("Runtime.evaluate", { expression: `document.getElementById("recipe-file")` });
    await t.cdp("DOM.setFileInputFiles", { files: [path], objectId: result.objectId });
    await pause(30); await t.quiet();
  };
  t.pick = (k) => t.run(`(() => { const b = document.getElementById("box"); b.value = "${k}"; b.dispatchEvent(new Event("change")); })()`);
  t.do = async () => { await t.press("#do"); await pause(30); await t.quiet(); };
  await t.until(`document.getElementById("where") && document.getElementById("where").querySelector("input") && document.readyState === "complete"`);
  if (hash) await t.until(`!document.getElementById("card").hidden || document.getElementById("waiting").innerText`);
  return t;
}
try {
  let t = await page(link(TOY));
  check("a link shows what's in it, and that it's caught", /UNDER THE SOFA/.test(await t.text("card-what")) && /^Caught/.test(await t.text("card-how")));
  check("and nothing can be done with it before something is on", await t.run(`document.getElementById("do").disabled`));
  await t.give("fm.files[0]", CALM);
  await t.usb();
  check("connected: which one, and its version", /your FM-1.*1\.3\.0-beta1/.test(await t.text("at")), await t.text("at"));
  check("every label says it is the FM-1's", await t.run(`[...document.querySelectorAll(".whose")].every((e) => e.textContent === "on your FM-1") && document.getElementById("to-legend").textContent === "On your FM-1"`));
  check("connecting wrote nothing", await t.run("fm.wrote.length === 0"));
  // all full: nobody chose, so nothing is offered
  await t.run(`fm.files.fill(fm.files[0]); 0`);
  await t.box();
  check("all sixteen full: no box is chosen for you", await t.run(`document.getElementById("box").value === "" && document.getElementById("do").disabled`) && /All sixteen/.test(await t.text("card-warn")), await t.text("card-warn"));
  await t.run(`(() => { const b = document.getElementById("box"); b.value = "6"; b.dispatchEvent(new Event("change")); })()`);
  check("chosen: it says what goes", /Replace what's in box 7/.test(await t.text("do")) && /this replaces it/.test(await t.text("card-warn")));
  // changed behind its back
  await t.give("fm.files[7]", TOY.map((x) => x).reverse());
  await t.press("#do"); await t.quiet();
  check("a box that changed since: left alone, and still nothing chosen", await t.run(`fm.wrote.length === 0 && document.getElementById("box").value === ""`) && /has changed/.test(await t.text("wrong")), await t.text("wrong"));
  await t.run(`fm.files[4] = null; 0`);
  await t.run(`document.getElementById("boxes").open = true`);
  await t.press("#look"); await pause(30); await t.quiet();
  check("the list: vibe, caught or wandering, and one this page can't read", await t.run(`document.querySelectorAll("#list li").length === 16 && /RAINY WINDOW, wandering/.test(document.querySelector("#list li").innerText) && /can't read it.*still save it/s.test(document.querySelectorAll("#list li")[6].innerText)`), await t.run(`document.getElementById("list").innerText.slice(0, 300)`));
  // the cable out while it writes, after the last message
  await t.run(`fm.unplugAt = 5; 0`);
  await t.press("#do"); await t.quiet();
  const said = await t.text("wrong");
  check("out at the last message: not known, never \"nothing changed\"", /may have arrived/.test(said) && !/Nothing was changed/.test(said), said);
  check("no box is aimed at any more, the creation is still there, and so is the version", await t.run(`document.getElementById("list").children.length === 0 && !document.getElementById("card").hidden && document.querySelector('input[name="to"]:checked').value === "play" && document.getElementById("do").disabled`)
    && /1\.3\.0-beta1/.test(await t.text("at")), await t.text("at"));
  const n = await t.run("fm.wrote.length");
  await t.run("fm.plug()"); await pause(200);
  check("plugged in again: nothing goes by itself", await t.run(`fm.wrote.length === ${n} && document.getElementById("do").disabled`));
  await t.run(`fm.version = "1.2.4-beta1"; 0`);
  await t.press("#connect"); await pause(30); await t.quiet();
  check("connected anew: it says who it is now, and still sends nothing", /1\.2\.4-beta1/.test(await t.text("at")) && await t.run(`fm.wrote.length === ${n}`));
  // silence, before the last message and after
  await t.run(`fm.files.fill(null, 1); fm.mute = 4; 0`);
  await t.box(); await t.press("#do"); await pause(30); await t.quiet();
  check("silent before the last message: nothing changed, and who else may be talking to it", /Nothing was changed.*session recorder/.test(await t.text("wrong")), await t.text("wrong"));
  await t.run(`fm.mute = null; fm.no = true; 0`);
  await t.box(); await t.press("#do"); await pause(30); await t.quiet();
  check("turned down: says so, and to look at its screen", /turned it down\. Nothing was changed\. Its screen says why/.test(await t.text("wrong")), await t.text("wrong"));
  await t.run(`fm.no = false; fm.wrote = []; 0`);
  await t.box(); await t.press("#do"); await pause(30); await t.quiet();
  check("then it works: which box, and where", /is in box 1 on your FM-1/.test(await t.text("said")) && await t.run(`String(fm.wrote) === "1" && document.getElementById("card").hidden`), [await t.text("said"), await t.text("wrong")]);

  // what an older one can't have
  t = await page("", `fm.engines = 1; fm.sofa = false; fm.version = "9.9";`);
  await t.usb();
  await t.until(`document.querySelector("#frame iframe").contentDocument.getElementById("go")`);
  await t.press('input[value="here"]');
  await t.run(`document.querySelector("#frame iframe").contentDocument.getElementById("go").click()`);
  check("switched on in the browser: it says it's that one", await t.until(`/Zoomies in this browser/.test(document.getElementById("at").innerText)`), await t.text("at"));
  await t.run(`navigator.clipboard.write = navigator.clipboard.writeText = async () => { throw new Error("no"); }; 0`);
  await t.press("#copy");
  check("no copying allowed: the link is there, selected, with the keyboard on it", await t.until(`document.activeElement.id === "link" && document.getElementById("link").selectionEnd > 200`));
  const mine = new URL(await t.run(`document.getElementById("link").value`)).hash;
  await t.run(`navigator.clipboard.write = async (x) => { window.got = await (await x[0].getType("text/plain")).text(); }; 0`);
  await t.press("#copy"); await t.quiet();
  check("copying allowed: said aloud, and the other way is gone", await t.until(`/^Link copied/.test(document.getElementById("said").innerText) && document.getElementById("by-hand").hidden && /#z=/.test(window.got)`));
  await t.run(`location.hash = ${JSON.stringify(mine)}; 0`);
  await t.until(`!document.getElementById("card").hidden`);
  check("opening it saved and replaced nothing", /This replaces/.test(await t.text("card-warn")));
  await t.press('input[value="fm1"]');
  check("an FM-1 from before these patterns is not sent it, whatever its version number", await t.run(`document.getElementById("do").disabled && fm.wrote.length === 0`) && /newer Zoomies/.test(await t.text("card-warn")), await t.text("card-warn"));
  await t.press("#never");
  check("cancelled: the keyboard has somewhere to be", await t.run(`document.activeElement !== document.body`) && /Nothing changed/.test(await t.text("said")));
  await t.run(`fm.later = true; 0`);
  await t.press("#look"); await pause(30); await t.quiet();
  check("boxes from a later Zoomies: not called empty", /later Zoomies/.test(await t.text("wrong")) && await t.run(`document.getElementById("list").children.length === 0`), await t.text("wrong"));

  t = await page("", `fm.version = "DEV"`);
  await t.usb();
  check("a test build: it can't say which, and that is said", /test build.*can't say which/.test(await t.text("at")), await t.text("at"));

  // who won't do
  for (const [what, before, like] of [["permission refused", `fm.deny = "NotAllowedError"`, /permission/], ["MIDI that won't start", `fm.deny = "InvalidStateError"`, /couldn't start MIDI/],
    ["another firmware", `fm.name = "Polly"`, /running Polly, not Zoomies/], ["two of them", `fm.many = 2`, /more than one FM-1/], ["none", `fm.many = 0`, /No FM-1 answered.*session recorder/]]) {
    t = await page("", before);
    await t.usb();
    check(`${what}: says so, and can be tried again`, like.test(await t.text("wrong")) && await t.run(`!document.getElementById("connect").disabled && document.getElementById("save").disabled`), await t.text("wrong"));
  }
  t = await page("", `navigator.requestMIDIAccess = undefined`);
  await t.press('input[value="fm1"]');
  check("a browser without MIDI: says which have it", /Chrome and Edge/.test(await t.text("plug-why")) && await t.run(`document.getElementById("connect").hidden`));

  // everything, and back again: what is in the zip is what was in the boxes, the empty ones are nobody's, and each file goes back where it was
  const CATCH = `URL.createObjectURL = (b) => { window.blob = b; return "blob:none"; }; HTMLAnchorElement.prototype.click = function () { if (this.download) window.named = this.download; };`;
  const kept = async (t) => ({ name: await t.run("window.named"), bytes: Uint8Array.from(await t.run(`blob.arrayBuffer().then((b) => [...new Uint8Array(b)])`)) });
  const next = [...TOY.subarray(0, 4), 6, ...TOY.subarray(5, -4)], crc = crc32(next), LATER = Uint8Array.from([...next, crc & 255, crc >> 8 & 255, crc >> 16 & 255, crc >>> 24]), same = (a, b) => Buffer.compare(Buffer.from(a), Buffer.from(b)) === 0;
  const dir = `${root}app/build/play/`;
  mkdirSync(dir, { recursive: true });
  t = await page("", CATCH);
  for (const [i, b] of [[0, CALM], [1, TOY], [5, CALM], [9, LATER], [16, TOY]]) await t.give(`fm.files[${i}]`, b);
  await t.usb();
  await t.press("#all"); await pause(30); await t.quiet();
  let zipped = await kept(t), inside = await unzip(zipped.bytes);
  check("every box of an FM-1: one zip, with the box in each name", /^zoomies-\d{4}-\d\d-\d\d\.zip$/.test(zipped.name)
    && inside.map((f) => f.name.slice(0, 7)).join() === "now-pla,box-01-,box-05-,box-09-,box-16-", inside.map((f) => f.name));
  check("and in it what was there, to the byte, one this page can't read too", [CALM, TOY, CALM, LATER, TOY].every((b, i) => same(b, inside[i].data)));
  check("it says how much, and whose", /what's playing and 4 boxes on your FM-1/.test(await t.text("said")), await t.text("said"));
  check("saving it all wrote nothing", await t.run("fm.wrote.length === 0"));
  check("one from before it could say: that an empty box isn't sure is said", /can't tell an empty box/.test(await t.text("said")), await t.text("said"));
  await t.run(`fm.found = 1; 0`); await t.press("#all"); await pause(30); await t.quiet();
  check("one that could read them all: that is said", /All sixteen boxes could be read, and the rest are empty/.test(await t.text("said")), await t.text("said"));
  // a box the FM-1 itself can't read: never "empty", never in a zip that looks whole, never written over
  await t.run(`fm.found = 2; fm.odd = 5; fm.whole = fm.files[5]; fm.files[5] = new Uint8Array(239).fill(7); window.named = ""; 0`);
  await t.press("#all"); await pause(30); await t.quiet();
  check("a box that can't be read: no zip, and it says which", await t.run(`window.named === ""`) && /No zip was made: box 5 can't be read/.test(await t.text("wrong")) && !await t.text("said"), await t.text("wrong"));
  check("the list calls it that, and the others can still be saved", await t.run(`(() => { const l = [...document.querySelectorAll("#list li")]; return /CAN'T BE READ/.test(l[4].textContent) && l[4].querySelectorAll("button").length === 1 && /empty/.test(l[5].textContent) && document.querySelectorAll("#list li.full").length === 4; })()`));
  await t.run(`document.querySelector("#list li:nth-child(5) button").click(); 0`); await pause(30);
  const raw = await kept(t);
  check("its bytes, when asked for by name, and not called a creation", raw.name === "box-05.unread" && raw.bytes.length === 239 && raw.bytes.every((x) => x === 7) && /isn't a creation/.test(await t.text("said")), raw.name);
  await t.run(`location.hash = ${JSON.stringify(link(CALM))}; 0`); await t.until(`!document.getElementById("card").hidden`);
  await t.box();
  check("and it can't be chosen to put something in", await t.run(`document.querySelector('#box option[value="4"]').disabled && document.getElementById("box").value !== "4"`));
  await t.press("#never");
  await t.run(`fm.found = 4; window.named = ""; 0`); await t.press("#all"); await pause(30); await t.quiet();
  check("none can be read: no zip, no list of empty boxes", await t.run(`window.named === "" && !document.getElementById("list").children.length`) && /can't read any of them/.test(await t.text("wrong")), await t.text("wrong"));
  await t.run(`fm.found = 0; fm.odd = 0; fm.files.fill(null, 1); 0`); await t.press("#all"); await pause(30); await t.quiet();
  check("none found: it doesn't say there were none", /No saved boxes were found. If you have packed any/.test(await t.text("said")), await t.text("said"));
  check("and nothing of all that wrote anything", await t.run("fm.wrote.length === 0"));
  await t.run(`fm.found = null; 0`);
  for (const [i, b] of [[1, TOY], [5, CALM], [9, LATER], [16, TOY]]) await t.give(`fm.files[${i}]`, b);
  await t.run(`fm.mute = 1; window.named = ""; 0`);
  await t.press("#all"); await pause(30); await t.quiet();
  check("an FM-1 that stops half way: no zip that looks whole", await t.run(`window.named === ""`) && /stopped answering/.test(await t.text("wrong")), await t.text("wrong"));
  await t.run(`fm.mute = null; fm.files.fill(null, 1); fm.wrote = []; 0`);
  for (const f of inside.slice(1)) {
    writeFileSync(dir + f.name, f.data);
    await t.choose(dir + f.name);
    if (f.name.startsWith("box-09")) { check("the one it can't read isn't put back by this page, and it says why", await t.run(`document.getElementById("card").hidden`) && /newer/.test(await t.text("wrong")), await t.text("wrong")); continue; }
    await t.box(); await t.pick(+f.name.slice(4, 6) - 1); await t.do();
  }
  check("each file opened again and put in its box: the same boxes", await t.run("String(fm.wrote)") === "1,5,16"
    && (await Promise.all([[1, TOY], [5, CALM], [16, TOY]].map(async ([i, b]) => same(b, await t.run(`[...fm.files[${i}]]`))))).every(Boolean), await t.run("String(fm.wrote)"));
  const evil = `${dir}<img src=x onerror=document.title=1>.zoomies`;
  writeFileSync(evil, "no");
  await t.choose(evil);
  check("a file name with markup in it is only words", /<img src=x/.test(await t.text("wrong")) && await t.run(`!document.querySelector("#wrong *")`), await t.text("wrong"));

  // a link that comes in while something else is going on
  t = await page("", `window.asking = navigator.requestMIDIAccess; navigator.requestMIDIAccess = () => new Promise((ok) => { window.allow = () => ok(asking()); });`);
  await t.press('input[value="fm1"]'); await t.press("#connect"); await pause(30);
  await t.run(`location.hash = ${JSON.stringify(link(TOY))}; 0`); await pause(100);
  await t.run("allow(); 0"); await t.quiet();
  check("a link opened while it was connecting: shown once that's done", await t.until(`!document.getElementById("card").hidden`, 2000), await t.text("said"));
  check("and what was said about the FM-1 is still there", /^Connected/.test(await t.text("said")), await t.text("said"));
  await t.do();
  check("sent: nothing at the top still says it's waiting to be chosen", await t.run(`String(fm.wrote) === "0" && document.getElementById("waiting").hidden && !location.hash`), await t.text("waiting"));

  // the browser's own keeping, seen from outside: over a reload, and when it can't
  const FULL = `{ const set = Storage.prototype.setItem; Storage.prototype.setItem = function (k, v) { if (top.full) throw new DOMException("full", "QuotaExceededError"); return set.call(this, k, v); }; }`;
  t = await page(link(TOY), CATCH, FULL);
  check("switched on", await t.on());
  await t.box(); await t.do();
  check("into a box in the browser: it says so", /is in box 1 in this browser/.test(await t.text("said")), [await t.text("said"), await t.text("wrong")]);
  await t.cdp("Page.reload"); await pause(300); await t.until(`document.readyState === "complete" && document.querySelector("#frame iframe")`);
  await t.on(); await t.press("#all"); await pause(30); await t.quiet();
  zipped = await kept(t); inside = await unzip(zipped.bytes);
  check("the page loaded again: the box is in the zip, as it went in", inside.length === 2 && inside[1].name.startsWith("box-01-") && same(inside[1].data, TOY), inside.map((f) => f.name));
  check("and it says whose", /in this browser/.test(await t.text("said")) && await t.run("fm.wrote.length === 0"), await t.text("said"));
  await t.run("window.full = true; 0");
  writeFileSync(`${dir}calm.zoomies`, CALM);
  const again = async () => { await t.choose(`${dir}calm.zoomies`); await t.box(); await t.pick(1); await t.do(); return t.text("wrong"); };
  let not = await again();
  check("no room left: it isn't called kept", /couldn't save it/.test(not), [not, await t.text("said")]);
  not = await again();
  check("nor the second time, with the same one in the same box", /couldn't save it/.test(not), [not, await t.text("said")]);
  check("and the page says so for boxes packed on the panel too", await t.run(`!document.getElementById("forgetful").hidden`));
  await t.press("#off");
  check("switched off: it doesn't say the boxes are all still here", !/boxes are still here/.test(await t.text("said")) && /couldn't save/.test(await t.text("wrong") + await t.text("said")), [await t.text("said"), await t.text("wrong")]);
  await t.run("window.full = false; 0");
  await t.on(); await t.run(`document.getElementById("boxes").open = true`); await t.press("#look"); await pause(30); await t.quiet();
  check("on again: the box that was kept is there, the other isn't", await t.run(`document.querySelectorAll("#list li.full").length`) === 1);
  await t.press("#off");
  check("and with room again: they are still here, and it says so", /boxes are still here/.test(await t.text("said")), await t.text("said"));

  // a key held on the computer's keyboard, and the window goes away: no keyup ever comes
  await t.on();
  const held = `[...document.querySelector("#frame iframe").contentDocument.querySelectorAll('[aria-pressed="true"]')].length`, press = (code) => t.inside(`const h = d.querySelector(".hit"); h.focus(); h.dispatchEvent(new d.defaultView.KeyboardEvent("keydown", { code: "${code}", key: "x", bubbles: true }))`);
  await press("Minus"); await press("KeyR");
  check("PAWS ON and a white key, held on the keyboard", await t.run(held) === 2, await t.run(held));
  await t.inside(`d.defaultView.dispatchEvent(new Event("blur"))`);
  check("the window loses focus: both are let go of", await t.run(held) === 0, await t.run(held));

  // Factory reset is the instrument's own: the page around it has to notice that it went off
  await t.on();
  await t.inside(`d.getElementById("reset").click(); d.getElementById("reset").click()`);
  check("factory reset: the page knows it's off, and offers nothing of the old one", await t.until(`document.getElementById("off").disabled && document.getElementById("save").disabled && !document.getElementById("asleep").hidden && !document.getElementById("list").children.length`, 4000));

  // the instrument's own MIDI ports, set to an FM-1: what it answers this page isn't sent there, as an FM-1 would take it for a question and answer back
  t = await page("", "window.sent = [];", `if (self !== top) {
    MIDIOutput.prototype.send = (d) => { top.sent.push([...d]); };
    const port = Object.defineProperties(Object.create(MIDIOutput.prototype), { name: { value: "FM-1" }, state: { value: "connected" } });
    navigator.requestMIDIAccess = async () => ({ inputs: new Map(), outputs: new Map([["o", port]]) });
  }`);
  await t.on();
  await t.until(`[...document.querySelector("#frame iframe").contentDocument.querySelectorAll("button")].some((b) => b.textContent === "MIDI ports")`);     // (put there a moment after it's on)
  await t.inside(`[...d.querySelectorAll("button")].find((b) => b.textContent === "MIDI ports").click()`); await pause(50);
  await t.inside(`const s = d.querySelector('select[aria-label^="MIDI output"]'); s.value = "FM-1"; s.dispatchEvent(new Event("change"))`);
  await t.press("#look"); await pause(30); await t.quiet();
  check("the page looks in the browser's boxes", /what's in them/.test(await t.text("said")), await t.text("wrong"));
  check("the picked port gets the notes and the clock", await t.until(`sent.some((d) => d[0] === 0xf8) && sent.some((d) => (d[0] & 0xf0) === 0x90)`));
  check("and none of the answers", await t.run(`!sent.some((d) => d[0] === 0xf0)`), await t.run(`sent.filter((d) => d[0] === 0xf0).length`));

  // a sound recipe: opened, shown with what it would go on and what would change, and put on only when asked. The FM-1 is the made-up one
  const DUST = `${root}tests/fixtures/dust-bunny.zoomies-sound`, RAINY = `${root}site/sounds/soft-rain.zoomies-sound`, WOOD = `${root}site/sounds/warm-wood.zoomies-sound`;     // (DUST: a sketch that was taken off the shelf, kept as a file to open)
  const WARM = file("site/examples/warm.zoomies");
  t = await page();
  check("the shelf's sketches are offered, and called what they are", await t.until(`document.querySelectorAll("#recipe-shelf button").length === 5`) && /made by numbers, and each card says whether anybody has listened/.test(await t.text("recipe-ours")), await t.text("recipe-ours"));
  check("with nothing on, a sound can't be saved", await t.run(`document.getElementById("recipe-save").disabled`));
  await t.sound(DUST);
  check("a sound opened with nothing on: shown, and nothing to press", /DUST BUNNY/.test(await t.text("recipe-card-name")) && /UNDER THE SOFA/.test(await t.text("recipe-from")) && await t.run(`document.getElementById("recipe-do").disabled`) && /Switch Zoomies on first/.test(await t.text("recipe-warn")), await t.text("recipe-warn"));
  await t.give("fm.files[0]", CALM);
  await t.usb();
  check("an FM-1 playing in another place: it says which two, and can't be pressed", /UNDER THE SOFA/.test(await t.text("recipe-warn")) && /RAINY WINDOW/.test(await t.text("recipe-warn")) && /Nothing changed/.test(await t.text("recipe-warn")) && await t.run(`document.getElementById("recipe-do").disabled`), await t.text("recipe-warn"));
  check("nothing was sent", await t.run(`fm.wrote.length`) === 0);
  await t.press("#recipe-never");
  check("cancel: gone, said, and the keyboard is back where it was", await t.run(`document.getElementById("recipe-card").hidden && document.activeElement.id === "recipe-file"`) && /Nothing changed/.test(await t.text("recipe-said")));
  await t.give("fm.files[0]", WARM);
  await t.press('#recipe-shelf button[data-sound="warm-wood.zoomies-sound"]'); await pause(30); await t.quiet();
  check("a sketch from the shelf, with the FM-1 in its place: what it goes on, and each knob", /[A-Z]+ [A-Z]+.*your FM-1.*SUNBEAM/.test(await t.text("recipe-onto")) && await t.run(`document.querySelectorAll("#recipe-changes li").length`) === 4
    && /^[A-Z]+ \d+ to \d+$/.test(await t.run(`document.querySelector("#recipe-changes li").textContent`)) && /4 knobs would change/.test(await t.text("recipe-warn")) && /It would be called [A-Z]+ [A-Z]+ then/.test(await t.text("recipe-warn")) && /HOME/.test(await t.text("recipe-warn")), `${await t.text("recipe-onto")} | ${await t.text("recipe-changes")}`);
  check("still nothing was sent", await t.run(`fm.wrote.length`) === 0);
  await t.give("fm.files[0]", TOY);     // (the player changed the place on the FM-1 meanwhile)
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("the place changed on the FM-1 since the card was drawn: not put on, and it says why", await t.run(`fm.wrote.length`) === 0 && /UNDER THE SOFA/.test(await t.text("recipe-wrong")), await t.text("recipe-wrong"));
  await t.give("fm.files[0]", WARM);
  await t.press('input[value="here"]'); await t.press('input[value="fm1"]'); await pause(30); await t.quiet();     // (looked at again)
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  const put = await t.run(`[...fm.files[0]]`), differ = put.flatMap((b, i) => (b !== WARM[i] && i < put.length - 4 ? [i] : []));
  check("put on: one creation written, to what plays, and it says what happened", await t.run(`fm.wrote.join()`) === "0" && /[A-Z]+ [A-Z]+ has the sound WARM WOOD now, on your FM-1, and is called [A-Z]+ [A-Z]+: 4 knobs changed/.test(await t.text("recipe-said")), await t.text("recipe-said") + await t.text("recipe-wrong"));
  check("four bytes of it differ, and its check sum", differ.length === 4 && differ.at(-1) - differ[0] < 28 && put.length === WARM.length, differ);
  check("the card is gone", await t.run(`document.getElementById("recipe-card").hidden`));
  await t.sound(`${root}site/examples/calm.zoomies`);
  check("a creation chosen as a sound: not opened, and it says what it is", /whole creation/.test(await t.text("recipe-wrong")) && await t.run(`document.getElementById("recipe-card").hidden`), await t.text("recipe-wrong"));
  // ---- only the sound (docs/explore/CONTRACT.md), and a sound to come back to (docs/explore/REFERENCE.md), with an FM-1 that says it takes a sound note
  const tweak = (f, k, to) => { const n = Uint8Array.from(f); n[214 + k] = to; const sum = crc32(n.slice(0, -4)); n.set([sum & 255, sum >> 8 & 255, sum >> 16 & 255, sum >>> 24], n.length - 4); return n; };
  const fmKnobs = () => t.run(`[...fm.files[0].slice(214, 242)]`), wood = JSON.parse(readFileSync(WOOD, "utf8")).knobs, doSays = () => t.run(`document.getElementById("recipe-do").textContent`);
  t = await page();
  await t.give("fm.files[0]", WARM);
  await t.usb();
  await t.press('#recipe-shelf button[data-sound="warm-wood.zoomies-sound"]'); await pause(30); await t.quiet();
  check("an older FM-1: the button says it is the old way, and the card says what that loses", await doSays() === "Put it on the old way" && /older one that can't change only the sound/.test(await t.text("recipe-warn")) && /which notes were your own is forgotten/.test(await t.text("recipe-warn"))
    && /PAWS ON/.test(await t.text("recipe-warn")), await t.text("recipe-warn"));
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  check("and no reference is kept on it, for there would be no coming back", /older one/.test(await t.text("ref-wrong")) && await t.run(`document.getElementById("ref-go").hidden && fm.wrote.length === 0 && fm.notes.length === 0`), await t.text("ref-wrong") + await t.text("ref-said"));
  t = await page("", "fm.sound = true; fm.version = '1.11.0-test';");
  await t.give("fm.files[0]", WARM);
  await t.usb();
  await t.press('#recipe-shelf button[data-sound="warm-wood.zoomies-sound"]'); await pause(30); await t.quiet();
  check("an FM-1 that takes a sound by itself: the card says only the sound, and that the tune goes on", await doSays() === "Put this sound on" && /Only the sound: the tune goes on as it is/.test(await t.text("recipe-warn")) && /which of them are yours/.test(await t.text("recipe-warn"))
    && /Saved to a box it would be called [A-Z]+ [A-Z]+/.test(await t.text("recipe-warn")) && await t.run(`fm.notes.length === 0 && fm.wrote.length === 0`), await t.text("recipe-warn"));
  // a knob turned on the FM-1 after the card was drawn: what was agreed to is not what would happen, so nothing is sent
  await t.give("fm.files[0]", tweak(WARM, 27, 33));
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("a knob turned on the FM-1 since the card was drawn: nothing sent, and the card is drawn again", await t.run(`fm.notes.length === 0 && fm.wrote.length === 0`) && /has changed since this card was drawn/.test(await t.text("recipe-wrong"))
    && await t.run(`document.querySelectorAll("#recipe-changes li").length`) === 5 && !await t.run(`document.getElementById("recipe-card").hidden`), await t.text("recipe-wrong"));
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("pressed again: one sound note, no creation, and the FM-1 has those 28 knobs", await t.run(`fm.notes.length === 1 && fm.took === 1 && fm.wrote.length === 0 && fm.notes[0][9] === 1`) && String(await fmKnobs()) === String(wood)
    && /has the sound WARM WOOD now, on your FM-1: 5 knobs changed, and the tune went on as it was/.test(await t.text("recipe-said")), await t.text("recipe-said") + await t.text("recipe-wrong"));
  check("the rest of what plays is as it was, byte for byte", await t.run(`(() => { const a = fm.files[0]; const w = Uint8Array.from([${[...tweak(WARM, 27, 33)]}]); return a.length === w.length && a.every((b, i) => b === w[i] || (i >= 214 && i < 242) || i >= a.length - 4); })()`));
  // it refuses
  await t.give("fm.files[0]", WARM);
  await t.press('#recipe-shelf button[data-sound="warm-wood.zoomies-sound"]'); await pause(30); await t.quiet();
  await t.run(`fm.no = true; fm.notes.length = 0; fm.took = 0; 0`);
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("the FM-1 refuses: said so, nothing changed, and it is not sent again", /didn't take the sound\. Nothing changed/.test(await t.text("recipe-wrong")) && String(await fmKnobs()) === String([...WARM.slice(214, 242)]) && await t.run(`fm.took === 0`), await t.text("recipe-wrong") + await t.text("recipe-said"));
  // no answer to the commit, and it did arrive: the page looks, says so, and sends nothing twice
  await t.run(`fm.no = false; fm.mute = 5; fm.notes.length = 0; fm.took = 0; 0`);
  await t.press("#recipe-do"); await t.until(`fm.took === 1`, 12000); await t.run(`fm.mute = null; 0`); await pause(30); await t.quiet();
  check("no answer, but it arrived: the page looked and says it is on, and it was done once", await t.run(`fm.took === 1`) && /No answer came, so this page looked, and it's on/.test(await t.text("recipe-said")) && String(await fmKnobs()) === String(wood), await t.text("recipe-said") + await t.text("recipe-wrong") + await t.text("wrong"));
  // unplugged before it could answer, and nobody can look: it doesn't claim either way
  await t.give("fm.files[0]", WARM);
  await t.press('#recipe-shelf button[data-sound="warm-wood.zoomies-sound"]'); await pause(30); await t.quiet();
  await t.run(`fm.unplugAt = 5; 0`);
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("unplugged as it was sent: it says it can't know, and claims neither", /disconnected/.test(await t.text("wrong")) && !/has the sound/.test(await t.text("recipe-said")), await t.text("wrong") + "|" + await t.text("recipe-said"));

  // a sound to come back to
  t = await page("", "fm.sound = true; fm.version = '1.11.0-test';");
  await t.give("fm.files[0]", WARM);
  await t.usb();
  const state = () => t.text("ref-state"), refSaid = () => t.text("ref-said"), refBad = () => t.text("ref-wrong"), shown = (id) => t.run(`!document.getElementById("${id}").hidden && !document.getElementById("${id}").disabled`);
  check("before anything is kept: one button, and it says how long a reference lasts", await shown("ref-keep") && !await shown("ref-go") && /while this page stays open and connected, and nowhere else/.test(await t.text("ref")) && /keeps moving/.test(await t.text("ref")));
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  check("kept: it reads what's playing, changes nothing, and says what and where", await t.run(`fm.notes.length === 0 && fm.wrote.length === 0`) && /Kept as your reference/.test(await refSaid()) && /nothing was saved/.test(await refSaid())
    && /Your reference: the sound [A-Z]+ [A-Z]+ had in SUNBEAM, kept at .* on your FM-1\..*had that very sound/.test(await state()) && await shown("ref-go") && await shown("ref-look") && !await shown("ref-return"), await state() + await refSaid());
  check("and the keyboard is on the way back", await t.run(`document.activeElement.id`) === "ref-go");
  // knobs turned on the FM-1: the page doesn't know until it looks, and says as of when
  await t.give("fm.files[0]", tweak(tweak(WARM, 0, 77), 22, 5));
  check("knobs turned on the FM-1: not shown until the page looks, and it says it last looked", /had that very sound\. Knobs turned on Zoomies since then show up when you look again/.test(await state()));
  await t.press("#ref-look"); await pause(30); await t.quiet();
  check("looked: which knobs differ, reference first, and nothing sent", /differed from it in 2 knobs/.test(await state()) && await t.run(`[...document.querySelectorAll("#ref-changes li")].map((l) => l.textContent).join("|")`) === `BRIGHT ${WARM[214]}, now 77|ROOMY ${WARM[236]}, now 5`
    && await t.run(`fm.notes.length === 0`), await state() + await t.run(`document.getElementById("ref-changes").innerText`));
  await t.press("#ref-go"); await pause(30); await t.quiet();
  check("back to the reference: one sound note without HOME's flag, the FM-1 has the reference's knobs, and the sound left behind is kept", await t.run(`fm.notes.length === 1 && fm.notes[0][9] === 0 && fm.wrote.length === 0`) && String(await fmKnobs()) === String([...WARM.slice(214, 242)])
    && /Back to your reference on your FM-1: 2 knobs changed, and the tune went on as it was/.test(await refSaid()) && /HOME's memory is as it was/.test(await refSaid()) && await shown("ref-return") && /had that very sound/.test(await state()) && /you were trying .* is kept too/.test(await state()), await refSaid() + await refBad());
  await t.press("#ref-return"); await pause(30); await t.quiet();
  check("and back to what was being tried: those knobs again", await t.run(`fm.notes.length === 2 && fm.notes[1][9] === 0`) && (await fmKnobs())[0] === 77 && (await fmKnobs())[22] === 5 && /Back to the sound you were trying/.test(await refSaid()) && /differed from it in 2 knobs/.test(await state()), await refSaid() + await refBad());
  await t.press("#ref-go"); await pause(30); await t.quiet();
  await t.press("#ref-go"); await pause(30); await t.quiet();
  check("the reference again, and again: the second time there is nothing to do, and nothing is sent", await t.run(`fm.notes.length === 3`) && /has your reference's sound already/.test(await refSaid()));
  // a knob turned while on the reference: going back to the tried sound would lose it, and nothing kept it
  await t.give("fm.files[0]", tweak(WARM, 3, 91));
  await t.press("#ref-return"); await pause(30); await t.quiet();
  check("a knob turned on the reference, then back to the tried sound: stopped, for that would be lost", await t.run(`fm.notes.length === 3`) && /would lose that\. Nothing changed/.test(await refBad()) && (await fmKnobs())[3] === 91, await refBad() + await refSaid());
  await t.press("#ref-return"); await pause(30); await t.quiet();
  check("pressed again, knowing: it goes", await t.run(`fm.notes.length === 4`) && (await fmKnobs())[0] === 77 && (await fmKnobs())[3] === WARM[217], await refBad() + await refSaid());
  // the place changed on the FM-1
  await t.give("fm.files[0]", TOY);
  await t.press("#ref-go"); await pause(30); await t.quiet();
  check("the FM-1 is in another place now: the reference is not put on, says why, and is still kept", await t.run(`fm.notes.length === 4`) && /SUNBEAM/.test(await refBad()) && /UNDER THE SOFA/.test(await refBad()) && /was in UNDER THE SOFA.*still kept/.test(await state()), await refBad() + "|" + await state());
  // another creation in the same place: the reference is a sound, so it goes on that one too
  await t.give("fm.files[0]", tweak(WARM, 5, 12));
  await t.press("#ref-go"); await pause(30); await t.quiet();
  check("back in its place: it goes on whatever plays there", await t.run(`fm.notes.length === 5`) && String(await fmKnobs()) === String([...WARM.slice(214, 242)]));
  // the other place to work with: it is not offered there, and not moved
  await t.press('input[value="here"]'); await pause(60); await t.quiet();
  check("with the browser's Zoomies chosen: the FM-1's reference is not offered, and says whose it is", !await shown("ref-go") && !await shown("ref-look") && /belongs to the Zoomies on your FM-1 and isn't offered in this browser/.test(await state()), await state());
  await t.press('input[value="fm1"]'); await pause(60); await t.quiet();
  check("chosen again: offered again", await shown("ref-go") && await shown("ref-look"));
  // replaced, deliberately
  await t.give("fm.files[0]", tweak(WARM, 9, 64));
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  check("kept again: the one before is replaced, and it says so", /Your reference is now/.test(await refSaid()) && /The one before is forgotten/.test(await refSaid()) && !await shown("ref-return") && await t.run(`document.getElementById("ref-keep").textContent`) === "Replace my reference with this sound");
  // the FM-1 refuses (its sound moved between the page's look and the note)
  await t.give("fm.files[0]", tweak(WARM, 9, 20));
  await t.run(`fm.no = true; 0`);
  await t.press("#ref-go"); await pause(30); await t.quiet();
  check("the FM-1 refuses a way back: nothing changed, and it says so", /Zoomies didn't take it\. Nothing changed/.test(await refBad()) && (await fmKnobs())[9] === 20, await refBad() + await refSaid());
  await t.run(`fm.no = false; 0`);
  // unplugged: the reference goes with it, and a new connection gets none
  await t.run(`fm.unplug(); 0`); await pause(100);
  check("unplugged: the reference went with that connection, and it says so", /went with the Zoomies it was kept on/.test(await refSaid()) && !await shown("ref-go") && await t.run(`document.getElementById("ref-keep").textContent`) === "Keep this sound as my reference", await refSaid() + await state());
  await t.run(`fm.plug(); 0`);
  await t.usb();
  check("plugged in and connected again: no reference is carried over", !await shown("ref-go") && await state() === "");
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  await t.press("#ref-drop"); await pause(30);
  check("forgotten when asked: gone, nothing sent, and the keyboard is on Keep", !await shown("ref-go") && /forgotten/.test(await refSaid()) && await t.run(`document.activeElement.id`) === "ref-keep");
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  await t.cdp("Page.reload", {});
  await t.until(`document.getElementById("ref-keep") && document.readyState === "complete"`);
  check("the page loaded again: nothing of it is left", await t.run(`document.getElementById("ref-go").hidden && document.getElementById("ref-state").textContent === ""`));

  // the Zoomies on the page itself, for real: save its sound, open it again, and the shelf's on its own creation
  t = await page("", `window.got = []; const make = URL.createObjectURL; URL.createObjectURL = (b) => { b.text().then((s) => got.push(s)); return make(b); };`);
  await t.on();
  await t.press('#ours button[data-try="calm"]'); await pause(30); await t.quiet(); await t.do();
  // saving a sound: read, shown with room for a name of its own, who made it and notes, and downloaded only when asked
  const type = (id, text) => t.run(`(() => { const e = document.getElementById("${id}"); e.value = ${JSON.stringify(text)}; e.dispatchEvent(new Event("input", { bubbles: true })); })()`);
  await t.press("#recipe-save"); await pause(30); await t.quiet();
  check("Save this sound: what was read is shown first, and nothing is downloaded yet", await t.run(`!document.getElementById("recipe-mine").hidden && got.length === 0 && document.activeElement.id === "recipe-mine-title"`)
    && /The sound HAUNTED BISCUIT had in this browser when this page read it .*for creations in RAINY WINDOW only\. The tune isn't in it/.test(await t.text("recipe-mine-what")) && await t.run(`document.querySelectorAll("#recipe-mine-knobs li").length`) === 28
    && /^BRIGHT \d+$/.test(await t.run(`document.querySelector("#recipe-mine-knobs li").textContent`)), await t.text("recipe-mine-what"));
  check("it says the name is the sound's and not the creation's, and that nothing is uploaded", /isn't the creation's name/.test(await t.text("recipe-mine")) && /Nothing is uploaded/.test(await t.text("recipe-mine")) && /none of these words goes to an FM-1/.test(await t.text("recipe-mine")));
  check("the fields take no more than a recipe holds", await t.run(`[["recipe-mine-title", 28], ["recipe-mine-by", 40], ["recipe-mine-notes", 240]].every(([id, n]) => document.getElementById(id).maxLength === n && document.querySelector('label[for="' + id + '"]'))`));
  await t.press("#recipe-mine-never"); await pause(30);
  check("cancel: gone, nothing downloaded, and the keyboard is back on the button", await t.run(`document.getElementById("recipe-mine").hidden && got.length === 0 && document.activeElement.id === "recipe-save"`) && /Nothing was saved/.test(await t.text("recipe-said")));
  await t.press("#recipe-save"); await pause(30); await t.quiet();
  check("opened again: the fields are empty", await t.run(`["recipe-mine-title", "recipe-mine-by", "recipe-mine-notes"].every((id) => document.getElementById(id).value === "")`));
  await t.run(`document.getElementById("recipe-mine-title").maxLength = 999; document.getElementById("recipe-mine-notes").maxLength = 9999; 0`);          // (as a page that was tampered with, or a paste past the limit)
  await type("recipe-mine-title", "<img src=x onerror=alert(1)>\u0000\u202e" + "A".repeat(60));
  await type("recipe-mine-by", "  Sam\n<b>bold</b>  ");
  await type("recipe-mine-notes", "line one\nline two \u2066<script>alert(2)</script>" + "n".repeat(500));
  await t.press("#recipe-mine-do"); await pause(60);
  const file0 = await t.until(`got.length === 1`) ? JSON.parse(await t.run(`got[0]`)) : {};
  check("downloaded: the words are cut to size, one line each, with nothing a screen can't draw, and the knobs are the 28 that were read", file0.name === "<img src=x onerror=alert(1)>".slice(0, 28) && file0.name.length <= 28 && file0.by === "Sam<b>bold</b>" && file0.notes.length === 240
    && !/[\u0000-\u001f\u202e\u2066]/.test(file0.name + file0.by + file0.notes) && file0.knobs.length === 28 && file0.world.name === "RAINY WINDOW" && /^Downloading .* as img-src-x-onerror-alert-1\.zoomies-sound/.test(await t.text("recipe-said")), JSON.stringify(file0).slice(0, 300) + await t.text("recipe-said"));
  check("nothing in those words became part of the page", await t.run(`!document.querySelector("#recipe img, #recipe script, #recipe b") && !window.alerted`));
  // opened again: its words are shown as text, and its name is its own
  const MINE = `${root}app/build/test-mine.zoomies-sound`;
  writeFileSync(MINE, JSON.stringify(file0));
  await t.sound(MINE);
  check("the file opened again: its own name, who made it and the notes, as plain text, and all 28 numbers to look at", (await t.text("recipe-card-name")).startsWith("<img src=x") && /By Sam<b>bold<\/b>\./.test(await t.text("recipe-from")) && /line one line two/.test(await t.text("recipe-from"))
    && await t.run(`!document.querySelector("#recipe-card img, #recipe-card b, #recipe-card script") && document.querySelectorAll("#recipe-knobs li").length === 28`) && /has this sound already/.test(await t.text("recipe-warn")), await t.text("recipe-from") + await t.text("recipe-warn"));
  await t.press("#recipe-never"); await pause(30);
  // with no words at all: the name is not borrowed from the creation
  await t.press("#recipe-save"); await pause(30); await t.quiet();
  await t.press("#recipe-mine-do"); await pause(60);
  check("saved without a name: called A SOUND, not by the creation's name", await t.until(`got.length === 2`) && JSON.parse(await t.run(`got[1]`)).name === "A SOUND" && !/HAUNTED BISCUIT"/.test(await t.run(`got[1]`)) && /a-sound\.zoomies-sound/.test(await t.text("recipe-said")) && JSON.parse(await t.run(`got[1]`)).by === "", await t.text("recipe-said"));
  await t.run(`got.length = 0; 0`);
  await t.press("#recipe-save"); await pause(30); await t.quiet(); await t.press("#recipe-mine-do"); await pause(60);
  check("the browser's own sound is saved as a small file that says its place", await t.until(`got.length === 1`) && /a-sound\.zoomies-sound.*RAINY WINDOW/.test(await t.text("recipe-said")) && JSON.parse(await t.run(`got[0]`)).knobs.length === 28, await t.text("recipe-said"));
  await t.sound(RAINY);
  check("a sketch for the place it's in: what would change, in the browser", /HAUNTED BISCUIT.*in this browser.*RAINY WINDOW/.test(await t.text("recipe-onto")) && /5 knobs would change/.test(await t.text("recipe-warn")), await t.text("recipe-onto") + await t.text("recipe-warn"));
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("put on in the browser", /HAUNTED BISCUIT has the sound SOFT RAIN now, in this browser: 5 knobs changed, and the tune went on as it was\. Hold HOME/.test(await t.text("recipe-said")), await t.text("recipe-said") + await t.text("recipe-wrong"));
  await t.press("#recipe-save"); await pause(30); await t.quiet(); await t.press("#recipe-mine-do"); await pause(60);
  check("and what plays there has those very knobs, under the name it was told", await t.until(`got.length === 2`) && await t.run(`JSON.stringify(JSON.parse(got[1]).knobs)`) === JSON.stringify(JSON.parse(readFileSync(RAINY, "utf8")).knobs) && !/"HAUNTED BISCUIT"/.test(await t.run(`got[1]`)));
  // a sound to come back to, for real: the page's own Zoomies, its own code reading the note, the tune playing on
  const soft = JSON.parse(readFileSync(RAINY, "utf8")), DRY = `${root}app/build/test-dry.zoomies-sound`, dry = { ...soft, name: "TEST DRY", knobs: soft.knobs.map((v, i) => (i === 20 || i === 22 ? 0 : v)) };
  writeFileSync(DRY, JSON.stringify(dry));
  const saved = async (n) => { await t.press("#recipe-save"); await pause(30); await t.quiet(); await t.press("#recipe-mine-do"); await pause(60); await t.until(`got.length === ${n}`); return JSON.stringify(JSON.parse(await t.run(`got[${n - 1}]`)).knobs); };
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  check("in the browser: the sound that's playing is kept as the reference, and nothing is downloaded or changed", /Kept as your reference: the sound [A-Z]+ [A-Z]+ has in RAINY WINDOW/.test(await t.text("ref-said")) && /in this browser\..*had that very sound/.test(await t.text("ref-state")) && await t.run(`got.length`) === 2, await t.text("ref-said") + await t.text("ref-wrong"));
  await t.sound(DRY);
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("another sound put on: the page knows from the answer how it differs from the reference", /has the sound TEST DRY now/.test(await t.text("recipe-said")) && /differed from it in 2 knobs/.test(await t.text("ref-state"))
    && await t.run(`[...document.querySelectorAll("#ref-changes li")].map((l) => l.textContent).join("|")`) === `ECHO ${soft.knobs[20]}, now 0|ROOMY ${soft.knobs[22]}, now 0`, await t.text("recipe-said") + await t.text("recipe-wrong") + await t.text("ref-state"));
  check("and what plays has it", await saved(3) === JSON.stringify(dry.knobs));
  await t.press("#ref-go"); await pause(30); await t.quiet();
  check("back to the reference: the instrument took it, and plays those knobs", /Back to your reference in this browser: 2 knobs changed/.test(await t.text("ref-said")) && await saved(4) === JSON.stringify(soft.knobs), await t.text("ref-said") + await t.text("ref-wrong"));
  await t.press("#ref-return"); await pause(30); await t.quiet();
  check("and back to the one being tried", /Back to the sound you were trying/.test(await t.text("ref-said")) && await saved(5) === JSON.stringify(dry.knobs), await t.text("ref-said") + await t.text("ref-wrong"));
  check("the instrument never stopped: it is on, and not muted by any of it", await t.run(`!document.getElementById("off").disabled`) && await t.inside(`return d.getElementById("mute").getAttribute("aria-pressed") !== "true"`));
  await t.press("#off"); await pause(50);
  check("switched off: the reference went with it, and it says so", /went with the Zoomies it was kept on/.test(await t.text("ref-said")) && await t.run(`document.getElementById("ref-go").hidden`), await t.text("ref-said"));

  // a shelf sound's card and its two clips: what it is said to be, nothing fetched or played until Play is pressed, one player, never on top of the instrument, and
  // nothing sent anywhere. On a screen as narrow as a phone's, with the keyboard. (Chrome's own phone emulation: not a phone, and not Safari)
  const SPY = `window.played = []; window.made = 0; const P = HTMLMediaElement.prototype.play; HTMLMediaElement.prototype.play = function () { played.push(this); return P.call(this); };
    const A = window.Audio; window.Audio = function (...a) { made++; return new A(...a); };`;
  const shelfed = async (name) => { await t.until(`document.querySelectorAll("#recipe-shelf button").length === 5`); await t.press(`#recipe-shelf button[data-sound="${name}.zoomies-sound"]`); await pause(30); await t.quiet(); };
  const label = (which) => t.run(`document.getElementById("recipe-hear-${which}").textContent`), going = () => t.until(`played.length && !played.at(-1).paused && played.at(-1).currentTime > 0`, 6000);
  const key = async (k, code) => { for (const type of ["keyDown", "keyUp"]) await t.cdp("Input.dispatchKeyEvent", { type, key: k, code: k, windowsVirtualKeyCode: code, ...(type === "keyDown" && k === "Enter" ? { text: "\r" } : {}) }); };
  t = await page("", SPY);
  await t.cdp("Emulation.setDeviceMetricsOverride", { width: 360, height: 780, deviceScaleFactor: 2, mobile: true });
  await shelfed("warm-wood");
  check("a sketch off the shelf: which place it is for, what it is meant to be, who listened and to what, and its licence", /only for creations in SUNBEAM/.test(await t.text("recipe-from")) && /By the Zoomies project/.test(await t.text("recipe-from"))
    && /Meant to be: Less bell and more knock/.test(await t.text("recipe-about")) && /Listened to: The owner of Zoomies, to the two clips on this card/.test(await t.text("recipe-about")) && !/Not listened to/.test(await t.text("recipe-about")) && /CC0-1\.0/.test(await t.text("recipe-about")), await t.text("recipe-about"));
  check("its two clips are offered and said to be not your tune, and nothing of them has been made or fetched", await t.run(`!document.getElementById("recipe-clips").hidden && !document.getElementById("recipe-hear").hidden && made === 0 && played.length === 0
    && !performance.getEntriesByType("resource").some((e) => /\.m4a/.test(e.name))`) && /aren't your tune, and playing one changes nothing/.test(await t.text("recipe-clips-what")), await t.text("recipe-clips-what"));
  check("on a screen 360 wide nothing of the card runs off the side", await t.run(`[...document.querySelectorAll("#recipe-card, #recipe-card button, #recipe-card p")].every((e) => e.hidden || e.closest("[hidden]") || (e.getBoundingClientRect().right <= innerWidth + 1 && e.getBoundingClientRect().left >= -1)) && document.documentElement.scrollWidth <= innerWidth + 1`));
  await t.run(`document.getElementById("recipe-hear-after").focus()`);
  await key("Enter", 13);
  check("Play, from the keyboard: that clip and no other, and it says which", await going() && await t.run(`played.length === 1 && /previews.warm-wood.after.m4a$/.test(played[0].src)`) && /SUNBEAM with WARM WOOD/.test(await t.text("recipe-clips-said")) && await label("after") === "Stop", await t.text("recipe-clips-said"));
  await t.press("#recipe-hear-before");
  check("the other one: the same player, on to that clip", await going() && await t.run(`made === 1 && played.length === 2 && played[0] === played[1] && /warm-wood\.before\.m4a$/.test(played[1].src)`) && await label("after") === "Play it with this sound" && await label("before") === "Stop");
  await t.press("#recipe-hear-before");
  check("pressed again: stopped, and said", await t.run(`played[0].paused`) && /Stopped/.test(await t.text("recipe-clips-said")) && await label("before") === "Play the place as it starts");
  await t.press("#recipe-hear-after"); await going();
  await t.press("#recipe-never");
  check("Cancel stops the clip with the card", await t.run(`played[0].paused && document.getElementById("recipe-card").hidden`) && /Nothing changed/.test(await t.text("recipe-said")));
  await t.sound(WOOD);
  check("the same sound opened from a file: no clips, and it says nobody here checked it", await t.run(`document.getElementById("recipe-clips").hidden`) && /From a file you opened/.test(await t.text("recipe-about")), await t.text("recipe-about"));
  await t.give("fm.files[0]", WARM);
  await t.usb();
  await shelfed("warm-wood");
  await t.press("#recipe-hear-after");
  check("with an FM-1 connected a clip plays, and the FM-1 is sent nothing", await going() && await t.run(`fm.wrote.length`) === 0 && !await t.run(`document.getElementById("recipe-do").disabled`));
  await t.press("#recipe-do"); await pause(30); await t.quiet();
  check("Put this sound on stops the clip, and only then is one creation written", await t.run(`played[0].paused`) && await t.run(`fm.wrote.join()`) === "0" && /has the sound WARM WOOD now/.test(await t.text("recipe-said")), await t.text("recipe-said") + await t.text("recipe-wrong"));
  // the Zoomies on the page, sounding: a clip won't start on top of it
  t = await page("", SPY);
  await t.on();
  await t.press('#ours button[data-try="calm"]'); await pause(30); await t.quiet(); await t.do();
  await shelfed("soft-rain");
  const before = await t.text("recipe-onto");
  await t.press("#recipe-hear-after"); await pause(200);
  check("with Zoomies sounding on the page a clip doesn't start: it says to press Mute first, and that the tune is left alone", await t.run(`played.length`) === 0 && /Press Mute on Zoomies first/.test(await t.text("recipe-clips-said")) && /nothing in it changes/.test(await t.text("recipe-clips-said")), await t.text("recipe-clips-said"));
  await t.inside(`d.getElementById("mute").click()`);
  await t.press("#recipe-hear-after");
  check("muted by its own Mute button: the clip plays", await going() && await t.run(`/soft-rain\.after\.m4a$/.test(played[0].src)`), await t.text("recipe-clips-said"));
  await t.inside(`d.getElementById("mute").click()`);
  check("Zoomies sounding again: the clip stops by itself", await t.until(`played[0].paused`, 4000) && /sounding again/.test(await t.text("recipe-clips-said")), await t.text("recipe-clips-said"));
  check("and Zoomies is on as it was, with the same creation, and the sound not put on", await t.run(`!document.getElementById("off").disabled && !document.getElementById("recipe-card").hidden`) && await t.text("recipe-onto") === before && /HAUNTED BISCUIT/.test(before), await t.text("recipe-onto"));
  // clips that are no longer of this sound in this Zoomies
  t = await page("", `${SPY} const F = window.fetch; window.fetch = (u, ...a) => (/previews\.json/.test(String(u)) ? F(u, ...a).then(async (r) => { const j = await r.json(); j.engine += 1; return new Response(JSON.stringify(j)); }) : F(u, ...a));`);
  await shelfed("warm-wood");
  check("clips made by another engine: said to be out of date, with nothing to press", await t.run(`!document.getElementById("recipe-clips").hidden && document.getElementById("recipe-hear").hidden`) && /aren't offered/.test(await t.text("recipe-clips-what")), await t.text("recipe-clips-what"));
  t = await page("", `${SPY} const F = window.fetch; window.fetch = (u, ...a) => (/previews\.json/.test(String(u)) ? Promise.resolve(new Response("", { status: 404 })) : F(u, ...a));`);
  await shelfed("warm-wood");
  check("no clips at all: the card is as it was, without them", await t.run(`document.getElementById("recipe-clips").hidden && !document.getElementById("recipe-card").hidden`) && /Meant to be/.test(await t.text("recipe-about")));

  // an example that shows one thing (docs/explore/EXAMPLES.md): words only. Opening its card plays nothing, sends nothing and starts nothing
  await t.run(`window.before = { made, played: played.length, sent: performance.getEntriesByType("resource").length }`);
  await shelfed("creep-in");
  check("an example that shows one thing is marked so on its button, and the two that were listened to are not", await t.run(`[...document.querySelectorAll("#recipe-shelf button")].filter((b) => b.textContent.endsWith(", shows one thing)")).map((b) => b.dataset.sound).join()`) === "creep-in.zoomies-sound,slow-sway.zoomies-sound,bare-floor.zoomies-sound");
  check("its card says what it shows, in plain words, who follows the knob, and what other instruments call it", await t.run(`!document.getElementById("recipe-lesson").hidden`) && /^What it shows: Notes fade in instead of landing/.test(await t.text("recipe-teaches"))
    && /Only Pancake and Zed follow SOFT/.test(await t.text("recipe-teaches")) && /the attack/.test(await t.text("recipe-teaches")), await t.text("recipe-teaches"));
  check("and how to hear it: on which example, with the reference, and that only that knob differs there", /open FANCY WHISKERS under "Try one of ours"/.test(await t.text("recipe-try")) && /keep that sound as your reference/.test(await t.text("recipe-try")) && /only SOFT differs/.test(await t.text("recipe-try")), await t.text("recipe-try"));
  check("it is not called listened to, and not a recommendation, and has no clips", /Not listened to, so it isn't a recommendation/.test(await t.text("recipe-about")) && !/Listened to:/.test(await t.text("recipe-about")) && /Nobody has listened to it yet/.test(await t.text("recipe-from"))
    && await t.run(`document.getElementById("recipe-clips").hidden`), await t.text("recipe-about"));
  check("opening it made no sound and fetched nothing but its own file", await t.run(`made === before.made && played.length === before.played && performance.getEntriesByType("resource").slice(before.sent).every((e) => e.name.includes("creep-in.zoomies-sound"))`),
    await t.run(`JSON.stringify(performance.getEntriesByType("resource").slice(before.sent).map((e) => e.name))`));
  check("on a screen 360 wide nothing of it runs off the side", await t.run(`[...document.querySelectorAll("#recipe-card, #recipe-card button, #recipe-card p, #recipe-shelf button")].every((e) => e.hidden || e.closest("[hidden]") || (e.getBoundingClientRect().right <= innerWidth + 1 && e.getBoundingClientRect().left >= -1)) && document.documentElement.scrollWidth <= innerWidth + 1`));
  await shelfed("slow-sway");
  check("one that moves two knobs names both", /only AMOUNT and SPEED differ;/.test(await t.text("recipe-try")) && /HAUNTED BISCUIT/.test(await t.text("recipe-try")), await t.text("recipe-try"));
  await shelfed("warm-wood");
  check("a sketch that shows nothing in particular has none of those words", await t.run(`document.getElementById("recipe-lesson").hidden`));

  // the reference, on a screen as narrow as a phone's, from the keyboard
  t = await page();
  await t.cdp("Emulation.setDeviceMetricsOverride", { width: 360, height: 780, deviceScaleFactor: 2, mobile: true });
  await t.on();
  await t.run(`document.getElementById("ref-keep").focus()`);
  await key("Enter", 13);
  await pause(30); await t.quiet();
  check("Keep, from the keyboard on a narrow screen: kept, and the keyboard is on the way back", /Kept as your reference/.test(await t.text("ref-said")) && await t.run(`document.activeElement.id`) === "ref-go", await t.text("ref-said") + await t.text("ref-wrong"));
  check("on a screen 360 wide nothing of it runs off the side", await t.run(`[...document.querySelectorAll("#ref, #ref button, #ref p, #ref li")].every((e) => e.hidden || (e.getBoundingClientRect().right <= innerWidth + 1 && e.getBoundingClientRect().left >= -1)) && document.documentElement.scrollWidth <= innerWidth + 1`));
  check("every button of it has words of its own and says what it is about", await t.run(`[...document.querySelectorAll("#ref button")].every((b) => b.textContent.trim().length > 8) && new Set([...document.querySelectorAll("#ref button")].map((b) => b.textContent)).size === 5`));
  await key("Enter", 13);
  await pause(30); await t.quiet();
  check("Go back, from the keyboard, with nothing changed: it says there is nothing to do", /has your reference's sound already/.test(await t.text("ref-said")), await t.text("ref-said") + await t.text("ref-wrong"));
  // nothing allowed to be kept at all, from the start
  t = await page(link(TOY), "", `Storage.prototype.setItem = Storage.prototype.getItem = () => { throw new DOMException("no", "SecurityError"); };`);
  check("storage refused: said before anything is made", await t.run(`!document.getElementById("forgetful").hidden`));
  await t.on();
  await t.press("#ref-keep"); await pause(30); await t.quiet();
  check("a reference needs no storage: it is kept in a browser that keeps nothing, and says it lasts only while the page is open", /Kept as your reference/.test(await t.text("ref-said")) && /nothing was saved/.test(await t.text("ref-said")), await t.text("ref-said") + await t.text("ref-wrong"));
  await t.box(); await t.do();
  check("it plays, takes the creation, and says it won't last", /couldn't save it/.test(await t.text("wrong")), await t.text("wrong"));
  await t.press("#off");
  check("and off is not called safe", !/boxes are still here/.test(await t.text("said")), await t.text("said"));
} finally {
  await c.close();
  server.closeAllConnections();
  server.close();
}
console.log(fails ? `the Play page's buttons: ${fails} FAILED` : "the Play page's buttons: nothing goes anywhere you didn't send it");
process.exit(fails ? 1 : 0);
