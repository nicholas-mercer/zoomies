// SPDX-License-Identifier: GPL-3.0-only
// The Play page's own buttons, pressed in a throwaway, muted Chrome, with an FM-1 made up in the page: no MIDI port of this computer is ever
// opened, as requestMIDIAccess is replaced before the page loads. What it checks is what a player is told, and that nothing is sent they didn't choose.
//   python3 site/build.py && node tests/play_test.mjs        (Node 22 and Chrome; CHROME=/path/to/it)
import { existsSync, readFileSync } from "node:fs";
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
const FAKE = `window.fm = { version: "1.3.0-beta1", name: "Zoomies", engines: 2, sofa: true, files: new Array(17).fill(null), wrote: [], mute: null, no: false, many: 1, deny: "", later: false };
navigator.requestMIDIAccess = async () => {
  if (fm.deny) throw new DOMException("no", fm.deny);
  const C = await import("/companion/companion.js"), enc = (s) => [...new TextEncoder().encode(s), 0], p16 = (v) => [v & 255, v >> 8 & 255], p32 = (v) => [...p16(v), ...p16(v >>> 16)];
  const access = new EventTarget(); access.inputs = new Map(); access.outputs = new Map();
  const VIBES = ["BIG ROOM, SMALL CAT", "BLACK FUR", "RUST CLAWS", "SUNBEAM", "3 AM", "TOY BOX", "RAINY WINDOW", "LASER POINTER", ...(fm.sofa ? ["UNDER THE SOFA"] : [])];
  const params = [...(fm.engines > 1 ? [{ id: 6, g: 0, name: "What plays", labels: ["the loop", "the living band"] }] : []), ...VIBES.map((name, i) => ({ id: 20 + i, g: 1, name, labels: [] }))];
  for (let n = 0; n < fm.many; n++) {
    const input = new EventTarget(), output = new EventTarget();
    Object.assign(input, { id: "i" + n, name: "FM-1 " + n, state: "connected", open: async () => 0 });
    Object.assign(output, { id: "o" + n, name: "FM-1 " + n, state: "connected", open: async () => 0 });
    let coming = null;
    const answer = (m) => {
      const b = m.body, op = b[0], i = b[1] | b[2] << 8, f = fm.files[i];
      if (m.cmd === 0x60) return [1, ...p32(7), ...p16(256), ...p16(512), ...p16(17), ...p16(params.length), ...enc("FM-1_TEST"), ...enc(fm.name), ...enc(fm.version), 0];
      if (m.cmd === 0x62) {
        if (op === 2) return b[1] < 2 ? [2, 0, b[1], 2, ...enc(["The FM-1", "Highest load"][b[1]])] : [2, 1, b[1], 2];
        const p = params[i];
        if (op === 0) return p ? [0, 0, ...p16(i), ...p16(params.length), ...p16(p.id), p.labels.length ? 1 : 0, p.g, 1, ...p32(0), ...p32(1), ...p32(0), ...p16(p.labels.length), ...enc(p.name), 0] : [0, 1, ...p16(i), ...p16(params.length)];
        if (op === 1) return [1, 0, ...p16(i), 0, 0, p.labels.length, ...p.labels.flatMap(enc)];
        return [op, 4];
      }
      const ok = (...x) => [op, 0, ...p16(i), ...x];
      if (op === 0) return ok(...p16(17), 2, fm.later && i ? 9 : 15, ...p32(f && !(fm.later && i) ? f.length : 0), ...p32(512), ...enc("f" + i));
      if (op === 1) { const at = b[3] | b[4] << 8; return ok(...p32(at), ...f.slice(at, at + 256)); }
      if (op === 2) return f ? ok(...p32(f.length), ...p32(C.crc32(f))) : [op, 2, ...p16(i)];
      if (op === 3) { coming = []; return ok(...p32(0)); }
      if (op === 4) { coming.push(...b.slice(7)); return ok(...p32(coming.length)); }
      if (op === 5) { if (!coming) return [op, 7, ...p16(i)]; const c = Uint8Array.from(coming); coming = null; if (fm.no) return [op, 6, ...p16(i)]; fm.files[i] = c; fm.wrote.push(i); return ok(...p32(c.length), ...p32(C.crc32(c))); }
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
const TOY = file("tests/fixtures/v1/vibe5-caught.zoomies"), CALM = file("site/examples/calm.zoomies");
const loaded = [];
async function page(hash = "", before = "") {
  const t = await c.tab();
  loaded.push(t);
  await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: `if (self === top) { ${FAKE} ${before} }` });
  await t.cdp("Page.navigate", { url: `${base}/play/${hash}` });
  t.until = async (what, ms = 12000) => { for (const end = Date.now() + ms; Date.now() < end; await pause(25)) if (await t.run(`!!(${what})`).catch(() => false)) return true; return false; };
  t.text = (id) => t.run(`document.getElementById("${id}").innerText`);
  t.press = (sel) => t.run(`document.querySelector(${JSON.stringify(sel)}).click()`);
  t.quiet = () => t.until(`!document.getElementById("connect").disabled && !document.getElementById("file").disabled`);
  t.give = (name, b) => t.run(`${name} = Uint8Array.from([${[...b]}]); 0`);
  t.usb = async () => { await t.press('input[value="fm1"]'); await t.press("#connect"); await pause(50); await t.quiet(); };
  t.box = async () => { await t.press('input[name="to"][value="box"]'); await pause(30); await t.quiet(); };
  await t.until(`document.getElementById("where") && document.getElementById("where").querySelector("input") && document.readyState === "complete"`);
  if (hash) await t.until(`!document.getElementById("card").hidden || document.getElementById("waiting").innerText`);
  return t;
}
try {
  let t = await page(link(TOY));
  check("a link shows what's in it, the band and that it's caught", /TOY BOX/.test(await t.text("card-what")) && /earlier band/.test(await t.text("card-band")) && /^Caught/.test(await t.text("card-how")));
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
  check("the browser's own tune: the new band's", /new band/.test(await t.text("card-band")));
  check("opening it saved and replaced nothing", /This replaces/.test(await t.text("card-warn")));
  await t.press('input[value="fm1"]');
  check("an FM-1 without that band is not sent it, whatever its version number", await t.run(`document.getElementById("do").disabled && fm.wrote.length === 0`) && /doesn't have that band/.test(await t.text("card-warn")), await t.text("card-warn"));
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
} finally {
  await c.close();
  server.closeAllConnections();
  server.close();
}
console.log(fails ? `the Play page's buttons: ${fails} FAILED` : "the Play page's buttons: nothing goes anywhere you didn't send it");
process.exit(fails ? 1 : 0);
