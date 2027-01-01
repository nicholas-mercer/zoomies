// SPDX-License-Identifier: GPL-3.0-only
// Keeping the sound (docs/keep-the-sound/README.md). First without a browser: the ring, the WAV, the listener, and the browser version's own app.wasm played for more
// than two minutes through all of them, faster than it sounds. Then the real buttons in a throwaway, muted Chrome, with a second listener that shares no code with the first.
//   python3 site/build.py && node tests/keep_test.mjs        (Node 22, and Chrome for the second half; CHROME=/path/to/it. sums or browser: only that half)
import { existsSync, readFileSync } from "node:fs";
import { Take, header, howLong, SECONDS } from "../site/js/keep.js";
import { serve, chrome, pause } from "../tools/measure_site.mjs";

const root = new URL("..", import.meta.url).pathname;
const site = process.env.ZOOMIES_SITE || `${root}app/build/site`;       // (ZOOMIES_SITE: another build of the site, such as one with a trial's instrument in it)
const only = process.argv[2];
let fails = 0;
const check = (what, ok, got = "") => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${JSON.stringify(got)}`}`); fails += !ok; };
// what a sample should become, said another way than keep-worklet.js says it
const want = (x) => { if (Number.isNaN(x)) return 0; const v = Math.min(1, Math.max(-1, x)) * 32767, a = Math.abs(v), w = Math.trunc(a) + (a - Math.trunc(a) >= 0.5 ? 1 : 0); return v < 0 ? 0 - w : w; };
const parse = (b) => { const v = new DataView(b.buffer, b.byteOffset, b.length), s = (at) => String.fromCharCode(...b.subarray(at, at + 4));
  return { ok: s(0) === "RIFF" && s(8) === "WAVE" && s(12) === "fmt " && s(36) === "data" && v.getUint32(4, true) === b.length - 8 && v.getUint32(16, true) === 16 && v.getUint16(20, true) === 1
      && v.getUint16(22, true) === 2 && v.getUint32(28, true) === v.getUint32(24, true) * 4 && v.getUint16(32, true) === 4 && v.getUint16(34, true) === 16 && v.getUint32(40, true) === b.length - 44,
    rate: v.getUint32(24, true), pcm: new Int16Array(b.buffer.slice(b.byteOffset + 44, b.byteOffset + b.length)) }; };
const read = async (it) => parse(new Uint8Array(await it.file.arrayBuffer()));

// ------------------------------------------------------------------------------------------------------------ the ring ---
if (only !== "browser") {
  // frame k is (k, -k): anything out of order, twice, missing or with left and right swapped shows
  const run = (from, n) => { const p = new Int16Array(n * 2); for (let i = 0; i < n; i++) { p[2 * i] = (from + i) % 30000; p[2 * i + 1] = -((from + i) % 30000); } return { pcm: p.buffer, from, n, loud: 0 }; };
  const right = (pcm, first, n) => pcm.length === n * 2 && pcm.every((x, i) => x + 0 === (i & 1 ? 0 - (first + (i >> 1)) % 30000 : (first + (i >> 1)) % 30000));
  let t = new Take(1000, 10), w = await read(t.wav());
  check("empty: a whole WAV with nothing in it", w.ok && w.pcm.length === 0 && t.wav().silent);
  t.add(run(0, 700)); w = await read(t.wav());
  check("short: what there is, and its length", w.ok && right(w.pcm, 0, 700) && t.seconds === 0.7);
  let fine = true;
  t = new Take(1000, 10);
  for (let at = 0, k = 0; at < 47000; k++) {
    const n = [1, 128, 4096, 777, 4095][k % 5];
    t.add(run(at, n)); at += n;
    if (k % 3) continue;
    const have = Math.min(at, 10000);
    fine &&= right((await read(t.wav())).pcm, at - have, have);
  }
  check("round and round, looked at in between: always the last ten seconds, in order, nothing twice", fine);
  t = new Take(1000, 10); t.add(run(0, 6000)); t.add(run(6000, 4000));
  check("exactly full", right((await read(t.wav())).pcm, 0, 10000)); t.add(run(10000, 1));
  check("and one frame past it", right((await read(t.wav())).pcm, 1, 10000));
  t = new Take(1000, 10); t.add(run(0, 25000));
  check("more at once than it holds", right((await read(t.wav())).pcm, 15000, 10000));
  t = new Take(1000, 10); t.add(run(500, 9000));
  const before = t.wav(); t.add(run(9500, 9000));
  check("a file already made doesn't change as the ring goes on", right((await read(before)).pcm, 500, 9000));
  t = new Take(1000, 10); t.add(run(0, 100)); t.add(run(300, 100));
  w = await read(t.wav());
  check("a piece that never came: silence as long as it was, and it's known", t.wav().holes === 1 && t.wav().missing === 200 && w.pcm.length === 800 && w.pcm.subarray(200, 600).every((x) => !x) && right(w.pcm.slice(600), 300, 100));
  t.add(run(400, 9000)); check("half of it gone round: only the rest counts", t.wav().missing === 200 && (t.add(run(9400, 800)), t.wav().missing === 100), t.wav().missing);
  t.add(run(10200, 5000)); check("and all of it: no more talk of it", t.wav().holes === 0);
  t.add(run(90000, 10)); w = await read(t.wav());
  check("a hole longer than the ring", w.pcm.length === 20000 && w.pcm.subarray(0, 19980).every((x) => !x) && right(w.pcm.slice(19980), 90000, 10) && t.wav().missing === 9990, t.wav().missing);
  t = new Take(1000, 10); t.wait(); t.add(run(0, 10)); t.wait(); t.wait(); t.add(run(10, 10));
  check("a pause: counted once, and nothing put in for it", t.wav().waits === 1 && right((await read(t.wav())).pcm, 0, 20));
  t = new Take(48000); t.add(run(0, 4096)); const ring = t.pcm;
  for (let i = 0; i < 5; i++) await t.wav().file.slice(0, 44).arrayBuffer();
  check("saved again and again: the same ring, and two minutes of 48,000 is 23 MB", t.pcm === ring && ring.byteLength === 23040000);
  for (const rate of [8000, 22050, 44100, 48000, 96000, 192000]) { const h = parse(new Uint8Array(header(0, rate))); fine &&= h.ok && h.rate === rate; }
  check("the header says the rate it is given", fine);
  check("lengths in words, never more than there is", [0, 0.9, 1, 59.99, 60, 61, 119.9, 120].map(howLong).join() === "less than a second,less than a second,1 second,59 seconds,1 minute,1 minute 1 second,1 minute 59 seconds,2 minutes", [0, 0.9, 1, 59.99, 60, 61, 119.9, 120].map(howLong));
}

// --------------------------------------------------------------------------- the listener, and the built instrument in it ---
async function sums() {
// the audio thread, as far as these two need one: a clock, a port, and somewhere to register
class Port { constructor() { this.out = []; } postMessage(m, moved) { this.out.push(moved?.length ? structuredClone(m, { transfer: moved }) : m); } tell(data) { return this.onmessage({ data }); } }
const made = {};
Object.assign(globalThis, { currentFrame: 0, currentTime: 0, sampleRate: 44100, AudioWorkletProcessor: class { constructor() { this.port = new Port(); } }, registerProcessor: (name, P) => { made[name] = P; } });
await import("../site/js/keep-worklet.js");
const emu = `${site}/emu/`;
await import(`${emu}app_worklet.js`);
await import(`${emu}worklet.js`);
const quantum = (p, l, r) => p.process(l ? [r ? [l, r] : [l]] : [[]], [[new Float32Array(128)]]);
const listener = (buffers = 8) => { const p = new made["zoomies-keep"](); for (let i = 0; i < buffers; i++) p.port.tell({ take: new ArrayBuffer(16384) }); return p; };
{
  const odd = [0, -0, 1, -1, 1.0001, -1.0001, 9, -9, Infinity, -Infinity, NaN, 0.5 / 32767, -0.5 / 32767, 0.49 / 32767, -0.49 / 32767, 1e-40, 1 / 32767, -1 / 32767, 0.99999, -0.99999];
  const l = new Float32Array(128), r = new Float32Array(128);
  for (let i = 0; i < 128; i++) { l[i] = odd[i % odd.length]; r[i] = i < 64 ? -odd[(i + 7) % odd.length] : Math.fround((i - 90) / 31); }
  const p = listener(), t = new Take(44100, 1);
  globalThis.currentFrame = 1000; quantum(p, l, r); p.port.tell({ flush: 1 });
  t.add(p.port.out[0]);
  check("every awkward sample comes out as it's written down, left and right", t.pcm.subarray(0, 256).every((x, i) => x + 0 === want((i & 1 ? r : l)[i >> 1])));
  check("louder than full is counted", p.port.out[0].loud === [...l, ...r].filter((x) => Math.abs(x) > 1).length && t.wav().loud === p.port.out[0].loud);
  globalThis.currentFrame = 1128; quantum(p); globalThis.currentFrame = 1256; quantum(p, l); p.port.tell({ flush: 2 });
  check("nothing coming in is silence, and one channel goes to both sides", (() => { const a = new Int16Array(p.port.out.at(-2).pcm); return a.subarray(0, 256).every((x) => !x) && a[256 + 4] === 32767 && a[256 + 5] === 32767; })());
  const q = listener(2), u = new Take(44100, 2);
  for (let k = 0; k < 100; k++) { globalThis.currentFrame = k * 128; if (k === 80) q.port.tell({ take: new ArrayBuffer(16384) }); quantum(q, l, r); }
  q.port.tell({ flush: 1 });
  for (const m of q.port.out) if (m.pcm) u.add(m);
  check("the page too slow to give buffers back: the listener makes none, and the hole is as long as it was", u.wav().holes === 1 && u.wav().missing === 80 * 128 - 8192 && u.end === 12800, u.wav());
  q.port.tell({ stop: true }); check("stopped: it lets go of its place", quantum(q, l, r) === false);
  // made, and the instrument's wire not there yet (a page that is slow between the two calls of keep.js open()): that is not silence anybody played
  const e = listener(), v = new Take(44100, 1);
  for (let k = 0; k < 5; k++) { globalThis.currentFrame = 5000 + k * 128; quantum(e); }
  e.port.tell({ flush: 1 });
  check("before the instrument is connected nothing is kept, and a save then has nothing in it", e.port.out.length === 1 && e.port.out[0].flushed === 1 && !e.port.out[0].pcm && (v.first === null) && v.wav().frames === 0, e.port.out);
  globalThis.currentFrame = 5640; quantum(e, l, r); globalThis.currentFrame = 5768; quantum(e); globalThis.currentFrame = 5896; quantum(e, l, r); e.port.tell({ flush: 2 });
  for (const m of e.port.out) if (m.pcm) v.add(m);
  check("the take begins with the first frame that arrived, not with the wait; and silence after that is kept as silence", v.first === 5640 && v.end === 384 && !v.wav().holes && v.pcm.subarray(0, 256).every((x, i) => x + 0 === want((i & 1 ? r : l)[i >> 1]))
    && v.pcm.subarray(256, 512).every((x) => !x) && v.pcm.subarray(512, 768).every((x, i) => x + 0 === want((i & 1 ? r : l)[i >> 1])), [v.first, v.end]);
}
{
  // more than two minutes of the instrument as the browser has it, with keys, knobs and PAWS ON in it, through worklet.js, then the listener, then the ring
  const RATE = 44100, frames = 131 * RATE, all = new Int16Array((frames + 128) * 2), fm = new made.fm1(), p = listener(4), t = new Take(RATE);
  await fm.onMessage({ type: "load", wasm: readFileSync(`${emu}app.wasm`), store: {}, master: 2800 });
  const say = (m) => fm.onMessage({ type: m[0], ...m[1] });
  const PAW = 1 << 30, script = [[4, "enc", { role: 1, n: 6 }], [6, "keys", { mask: 1 }], [6.3, "keys", { mask: 0 }], [9, "enc", { role: 3, n: 5 }], [20, "master", { value: 4096 }], [60, "buttons", { mask: 1 << 11 }], [60.1, "buttons", { mask: 0 }],
    [100, "keys", { mask: PAW }], [101, "keys", { mask: PAW | 8 }], [104, "keys", { mask: 0 }], [115, "enc", { role: 4, n: -8 }]];
  let n = 0, loud = 0;
  const out = [new Float32Array(128), new Float32Array(128)];
  const t0 = performance.now();
  for (; n < frames; n += 128) {
    globalThis.currentFrame = n; globalThis.currentTime = n / RATE;
    while (script.length && script[0][0] <= n / RATE) { const [, type, m] = script.shift(); say([type, m]); }
    fm.process([], [out]); quantum(p, out[0], out[1]);
    for (let i = 0; i < 128; i++) for (const c of [0, 1]) { const x = want(out[c][i]); all[(n + i) * 2 + c] = x; if (Math.abs(x) > 300) loud++; }
    fm.port.out.length = 0;
    for (const m of p.port.out.splice(0)) if (m.pcm) { t.add(m); p.port.tell({ take: m.pcm }); }
  }
  p.port.tell({ flush: 1 }); t.add(p.port.out[0]);
  const w = await read(t.wav()), last = all.subarray((n - SECONDS * RATE) * 2, n * 2);
  let off = 0; for (let i = 0; i < last.length; i++) off += last[i] !== w.pcm[i];
  check(`${Math.round(n / RATE)} seconds of the built instrument, played: the file is its last ${SECONDS}, every one of ${last.length} numbers`, w.ok && w.rate === RATE && w.pcm.length === last.length && !off && loud > n / 2 && !t.wav().holes, [off, loud, w.pcm.length]);
  console.log(`       (in ${((performance.now() - t0) / 1000).toFixed(1)} seconds)`);
}

}
if (only !== "browser") await sums();
if (only === "sums") {
  console.log(fails ? `keeping the sound, the sums: ${fails} FAILED` : "keeping the sound, the sums: every number is where it was");
  process.exit(fails ? 1 : 0);
}

// ------------------------------------------------------------------------------------------------------ in a browser ---
const where = process.env.CHROME || ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(existsSync);
if (!where) {
  console.log(`keeping the sound: ${process.env.CI ? "no Chrome to try it in" : "the buttons are NOT TESTED, there is no Chrome here (CHROME=/path/to/it)"}`);
  process.exit(process.env.CI || fails ? 1 : 0);
}
process.env.CHROME = where;
const server = await serve(site), base = `http://127.0.0.1:${server.address().port}`, c = await chrome();
// what a page was told to download, and every connection made in the instrument's window
const TOP = `URL.createObjectURL = (b) => { window.blob = b; window.urls = (window.urls || 0) + 1; return "blob:" + urls; }; window.gone = []; URL.revokeObjectURL = (u) => gone.push(u);
  HTMLAnchorElement.prototype.click = function () { if (this.download) window.named = this.download; };`;
const FRAME = `window.wires = []; { const { connect, disconnect } = AudioNode.prototype;
  AudioNode.prototype.connect = function (to, ...x) { wires.push(["+", this, to]); return connect.call(this, to, ...x); };
  AudioNode.prototype.disconnect = function (...x) { wires.push(["-", this, x[0]]); return disconnect.apply(this, x); }; }`;
let open = null;
async function page(top = "", frame = "") {
  if (open) await open.close();
  const t = open = await c.tab();
  t.asked = []; t.on(({ method, params: p }) => { if (method === "Network.requestWillBeSent") t.asked.push(p.request.url); });
  await t.cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
  await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: `if (self === top) { ${TOP} ${top} } else { ${FRAME} ${frame} }` });
  if (+process.env.KEEP_SLOW > 1) await t.cdp("Emulation.setCPUThrottlingRate", { rate: +process.env.KEEP_SLOW });     // (the page's own thread that many times slower; the audio thread is not)
  await t.cdp("Page.navigate", { url: `${base}/play/` });
  t.until = async (what, ms = 12000) => { for (const end = Date.now() + ms; Date.now() < end; await pause(25)) if (await t.run(`!!(${what})`).catch(() => false)) return true; return false; };
  t.text = (id) => t.run(`document.getElementById("${id}").textContent`);
  t.press = (id) => t.run(`document.getElementById("${id}").click()`);
  t.seen = (id) => t.run(`document.getElementById("${id}").getClientRects().length > 0`);
  t.inside = (js) => t.run(`((d, w) => { ${js} })(document.querySelector("#frame iframe").contentDocument, document.querySelector("#frame iframe").contentWindow)`);
  t.switchOn = async () => { await t.until(`document.querySelector("#frame iframe").contentDocument.getElementById("go")`); await t.inside(`d.getElementById("go").click()`); return t.until(`!document.getElementById("off").disabled`); };
  t.keep = async () => { await t.press("sound-start"); return t.until(`!document.getElementById("sound-save").hidden && !document.getElementById("sound-save").disabled`); };
  t.save = async () => { await t.run(`window.named = ""; document.getElementById("sound-said").textContent = ""; 0`); await t.press("sound-save"); await t.until(`window.named && document.getElementById("sound-said").textContent`); return t.text("sound-said"); };
  t.wav = async () => parse(new Uint8Array(Buffer.from(await t.run(`blob.arrayBuffer().then((b) => { const u = new Uint8Array(b); let s = ""; for (let i = 0; i < u.length; i += 32768) s += String.fromCharCode(...u.subarray(i, i + 32768)); return btoa(s); })`), "base64")));
  await t.until(`document.readyState === "complete" && document.getElementById("sound-state").textContent`);
  return t;
}
// Is a saved file, number for number, what the second pair of ears heard? Those ears tell the page 344 times a second, and a busy page reads them late. So it is not
// asked after a wait of some length, but once they have told of a frame that came after the file was made: then all of the file is in what they heard, or it never will be.
// If it doesn't fit, it says where the file's first sound is in what they heard, and what the file has before it: that is the evidence, not "it failed".
async function fitsWhatWasHeard(t, file, said = "") {
  const mark = await t.inside("const ac = w.wires[0][1].context; return Math.ceil(ac.currentTime * ac.sampleRate) + 128");
  const told = await t.until(`(() => { const h = document.querySelector("#frame iframe").contentWindow.heard; return h.length && h.at(-1)[0] >= ${mark}; })()`, 20000);
  const heard = await t.inside(`w.ears.port.onmessage = null; return w.heard.map(([f, c]) => [f, ...c.map((x) => btoa(String.fromCharCode(...new Uint8Array(x.buffer))))])`);
  const floats = (s) => { const b = Buffer.from(s, "base64"); return new Float32Array(b.buffer.slice(b.byteOffset, b.byteOffset + b.length)); };
  const n = heard.length * 128, ref = new Int16Array(n * 2); let sound = 0;
  heard.forEach(([, l, r], k) => { if (!l) return; const a = floats(l), b = floats(r ?? l); for (let i = 0; i < 128; i++) { ref[(k * 128 + i) * 2] = want(a[i]); ref[(k * 128 + i) * 2 + 1] = want(b[i]); if (Math.abs(a[i]) > 0.01) sound++; } });
  // where the file begins in what the other one heard: only one place fits
  const fits = (at) => { for (let i = 0; i < file.pcm.length; i++) if (file.pcm[i] !== ref[at * 2 + i]) return false; return true; };
  let at = -1; for (let i = 0; i + file.pcm.length / 2 <= n && at < 0; i += 128) if (fits(i)) at = i;
  // .. and over the stretch the file covers, their notes have to be of one frame after another: each says which frame of the clock it is. (Before that stretch they
  // needn't be: they too are made first and connected a moment later, and a browser may or may not run them in between)
  const k0 = Math.max(at, 0) / 128, k1 = at < 0 ? heard.length : k0 + Math.ceil(file.pcm.length / 2 / 128);
  let whole = true; for (let k = k0 + 1; k < k1; k++) whole &&= heard[k][0] === heard[k0][0] + (k - k0) * 128;
  const got = { whole, at, sound, n, told };
  if (at >= 0 && whole) return got;
  const loud = file.pcm.findIndex((x) => Math.abs(x) > 300) >> 1;
  let there = -1; for (let i = 0; i + 64 <= n && there < 0 && loud >= 0; i++) { let ok = true; for (let k = 0; k < 128 && ok; k++) ok = file.pcm[loud * 2 + k] === ref[i * 2 + k]; if (ok) there = i; }
  const from = there - loud;             // the frame of theirs the file would begin at
  let same = 0; if (there >= 0 && from >= 0) while (same < file.pcm.length && from * 2 + same < ref.length && file.pcm[same] === ref[from * 2 + same]) same++;
  console.log("       ", JSON.stringify({ theirFirstFrame: heard[0]?.[0], theirFrames: n, toldPastTheFile: told, fileFrames: file.pcm.length / 2, fileFirstSoundAt: loud, whichIsTheirFrame: there, soTheFileBeginsAtTheirs: from,
    agreesFromItsStartFor: same >> 1, fileBegins: [...file.pcm.slice(0, 8)], theirsThere: from >= 0 ? [...ref.slice(from * 2, from * 2 + 8)] : [], said }));
  return got;
}
// a second pair of ears, on the same node: raw floats with the clock's frame
const EARS = `const code = 'registerProcessor("ears", class extends AudioWorkletProcessor { process(i) { this.port.postMessage([currentFrame, i[0].map((x) => x.slice())]); return true; } })';
  w.heard = []; const ac = w.wires[0][1].context, url = w.URL.createObjectURL(new w.Blob([code], { type: "text/javascript" }));
  return ac.audioWorklet.addModule(url).then(() => { const e = new w.AudioWorkletNode(ac, "ears", { channelCount: 2, channelCountMode: "explicit" }); e.port.onmessage = (m) => w.heard.push(m.data); w.ears = e; w.wires[0][1].connect(e); e.connect(ac.destination); w.wires.splice(-2); return true; });`;
try {
  let t = await page();
  check("off: there is nothing to save, and it says what to do", /Switch Zoomies on first/.test(await t.text("sound-state")) && await t.run(`document.getElementById("sound-start").disabled`) && !await t.seen("sound-save"), await t.text("sound-state"));
  await t.switchOn();
  await pause(300);
  check("switched on: not keeping, and it says so", /^Not keeping/.test(await t.text("sound-state")) && !await t.seen("keeping") && !await t.seen("sound-save"), await t.text("sound-state"));
  check("nothing listens yet: the instrument's two connections, and no recorder fetched", await t.inside(`return w.wires.length === 2 && w.wires[0][2] === w.wires[1][1] && w.wires[1][2] === w.wires[1][1].context.destination`) && !t.asked.some((u) => /keep-worklet/.test(u)), await t.inside("return w.wires.length"));
  await t.inside(EARS);
  check("started", await t.keep(), [await t.text("sound-state"), await t.text("sound-wrong")]);
  check("it says so, up by the instrument too", /^Keeping the sound/.test(await t.text("sound-state")) && await t.seen("keeping") && !await t.seen("sound-start"));
  check("one more wire out of the instrument, and only silence behind it", await t.inside(`const [a, b] = w.wires.slice(2); return w.wires.length === 4 && a[1] !== w.wires[0][1] && a[2] === a[1].context.destination && b[1] === w.wires[0][1] && b[2] === a[1]`));
  // played while it keeps: a key, PAWS ON, a knob, and Mute, which it is ahead of
  await t.inside(`d.getElementById("mute").click()`);
  const key = (code, up) => t.inside(`const h = d.querySelector(".hit"); h.focus(); h.dispatchEvent(new w.KeyboardEvent("${up ? "keyup" : "keydown"}", { code: "${code}", key: "x", bubbles: true }))`);
  await key("KeyT"); await pause(400); await key("Minus"); await pause(500); await key("KeyE"); await pause(900); await key("Minus", true); await key("KeyE", true); await key("KeyT", true);
  await key("ArrowUp"); await pause(1500);
  const said = await t.save(), name = await t.run("named"), file = await t.wav();
  check("saved: how long, under what name, and that Mute isn't in it", /^Downloading \d+ seconds? of sound as zoomies-\d{4}-\d\d-\d\d-\d{6}\.wav\..*muted, but the file isn't/.test(said) && said.includes(name), said);
  const fit = await fitsWhatWasHeard(t, file, said);
  check(`in Chrome, at ${file.rate}: ${(file.pcm.length / 2 / file.rate).toFixed(1)} s of it, each of ${file.pcm.length} numbers what the other listener heard`, file.ok && fit.whole && fit.at >= 0 && fit.sound > 10000 && file.pcm.length / 2 / file.rate > 2.5, { ...fit, frames: file.pcm.length / 2 });
  check("and it's the rate the browser runs at", file.rate === await t.inside("return w.wires[0][1].context.sampleRate"));
  // on it goes
  await pause(1200);
  await t.save();
  const more = await t.wav();
  check("saved again: longer, and it begins with all of the first", more.pcm.length > file.pcm.length + file.rate && file.pcm.every((x, i) => x === more.pcm[i]));
  check("the first file's address was let go of", await t.run(`gone.includes("blob:1") && !gone.includes("blob:2")`));
  // paused by the browser: the clock stands still, and nothing is made up for the wait
  const clock = () => t.inside("return w.wires[0][1].context.currentTime");
  await t.inside(`return w.wires[0][1].context.suspend().then(() => 1)`); await pause(1100);
  check("paused by the browser: it says so", await t.until(`/paused/.test(document.getElementById("sound-state").textContent)`, 3000), await t.text("sound-state"));
  const t1 = await clock(); await t.save(); const still = await t.wav();
  await t.inside(`return w.wires[0][1].context.resume().then(() => 1)`); await pause(700);
  const after = await t.save(), then = await t.wav(), t2 = await clock();
  check("a save while it's paused works", still.ok && still.pcm.length >= more.pcm.length);
  check("the wait isn't in the file, and it says so", /leaves the wait out/.test(after) && (then.pcm.length - still.pcm.length) / 2 / then.rate <= t2 - t1 + 0.1 && still.pcm.every((x, i) => x === then.pcm[i]), [after, then.pcm.length - still.pcm.length, t2 - t1]);
  // an FM-1 is another matter
  await t.run(`document.querySelector('input[value="fm1"]').click()`);
  check("working with an FM-1: whose sound it is stays clear, and it can still be saved or stopped", /not your FM-1/.test(await t.text("sound-state")) && await t.seen("sound-save") && await t.seen("sound-stop"), await t.text("sound-state"));
  await t.press("sound-stop");
  check("stopped and cleared: gone, unplugged, and not on offer for an FM-1", /Stopped and cleared/.test(await t.text("sound-said")) && /can't record an FM-1/.test(await t.text("sound-state")) && !await t.seen("sound-save") && !await t.seen("keeping")
    && await t.run(`document.getElementById("sound-start").disabled && document.activeElement !== document.body`) && await t.inside(`const [a, b] = w.wires.slice(-2); return a[0] === "-" && b[0] === "-" && a[1] === w.wires[0][1] && !!a[2]`));
  await t.run(`document.querySelector('input[value="here"]').click()`);
  await t.keep(); await t.save();
  check("started again: from nothing", (await t.wav()).pcm.length / 2 < 3 * file.rate);
  // off, with something kept
  await t.press("off");
  check("switched off: it has stopped, and what there was can still be saved", /^Stopped\..*still here/.test(await t.text("sound-state")) && !await t.seen("keeping") && /^Downloading/.test(await t.save()) && (await t.wav()).pcm.length > 0, await t.text("sound-state"));
  await t.switchOn();
  check("on again: it doesn't start by itself", /^Stopped/.test(await t.text("sound-state")) && !await t.seen("keeping") && await t.inside("return w.wires.length === 2"));
  await t.press("sound-stop");
  check("cleared: it can be started", /^Not keeping/.test(await t.text("sound-state")) && await t.run(`!document.getElementById("sound-start").disabled && document.activeElement.id === "sound-start"`));
  await t.run(`document.getElementById("sound-start").click(); document.getElementById("sound-start").click()`);
  check("pressed twice: started once", await t.until(`!document.getElementById("sound-save").hidden && !document.getElementById("sound-save").disabled`) && await t.inside("return w.wires.length === 4"));
  await t.inside(`d.getElementById("reset").click(); d.getElementById("reset").click()`);
  check("factory reset: stopped, not started again", await t.until(`/^Stopped/.test(document.getElementById("sound-state").textContent)`));
  await t.cdp("Page.reload"); await pause(300); await t.until(`document.readyState === "complete" && document.querySelector("#frame iframe")`); await t.switchOn();
  check("the page loaded again: nothing left, nothing kept", /^Not keeping/.test(await t.text("sound-state")) && await t.run(`Object.keys(localStorage).every((k) => /^zoomies-emu/.test(k))`), await t.run("Object.keys(localStorage)"));

  // a page that is slow between making the recorder and connecting the instrument to it, made on purpose: the wire arrives a fifth of a second late. (This is what failed
  // one run in six on a busy computer: the file began with a few milliseconds of silence that nobody played)
  t = await page("", `{ const { connect } = AudioNode.prototype, late = connect; AudioNode.prototype.connect = function (to, ...x) {
    if (to instanceof AudioWorkletNode && to !== window.ears && this instanceof AudioWorkletNode && window.ears) { setTimeout(() => late.call(this, to, ...x), 200); return to; }
    return late.call(this, to, ...x); }; }`);
  await t.switchOn(); await pause(300); await t.inside(EARS);
  check("started, with the instrument's wire a fifth of a second late", await t.keep(), [await t.text("sound-state"), await t.text("sound-wrong")]);
  await pause(1200);
  const lateSaid = await t.save(), lateFile = await t.wav(), lateFit = await fitsWhatWasHeard(t, lateFile, lateSaid);
  check("the file begins with what the instrument played, not with the wait before it was connected", lateFile.ok && lateFit.whole && lateFit.at >= 0 && lateFit.sound > 1000 && lateFile.pcm.length / 2 / lateFile.rate > 0.8, { ...lateFit, frames: lateFile.pcm.length / 2 });

  // off while it is still starting, and then on again
  t = await page("", `{ const add = AudioWorklet.prototype.addModule; AudioWorklet.prototype.addModule = function (u) { return /keep-worklet/.test(u) && top.slow ? new Promise(() => {}) : add.call(this, u); }; }`);
  await t.switchOn(); await t.run("window.slow = true; 0"); await t.press("sound-start");
  check("starting: it says so, and there is nothing to save", await t.text("sound-start") === "Starting…" && !await t.seen("sound-save"));
  await t.press("off"); await t.run("window.slow = false; 0"); await t.switchOn();
  check("switched off meanwhile, and on: it can be started", await t.keep());

  // what can go wrong, and the music goes on
  const playing = async () => { const a = await t.inside("return w.wires[0][1].context.currentTime"); await pause(200); return await t.inside("return w.wires[0][1].context.currentTime") > a && await t.inside(`return w.wires.filter((x) => x[0] === "+" && x[1] === w.wires[0][1]).length`) >= 1; };
  for (const [what, top, frame, like] of [["the recorder doesn't load", "", `{ const add = AudioWorklet.prototype.addModule; AudioWorklet.prototype.addModule = function (u) { return /keep-worklet/.test(u) ? Promise.reject(new DOMException("no", "AbortError")) : add.call(this, u); }; }`, /didn't start/],
    ["no memory for it", `window.Int16Array = class { constructor() { throw new RangeError("Array buffer allocation failed"); } };`, "", /isn't enough memory/]]) {
    t = await page(top, frame);
    await t.switchOn(); await t.press("sound-start"); await t.until(`document.getElementById("sound-wrong").textContent`);
    check(`${what}: says so, the music goes on, and it can be tried again`, like.test(await t.text("sound-wrong")) && await playing() && await t.run(`!document.getElementById("sound-start").disabled`) && !await t.seen("sound-save"), await t.text("sound-wrong"));
  }
  // (the recorder as it is served, but it can be made to throw where it works, on the audio thread: an event made up here isn't what a browser does)
  t = await page("", `{ const add = AudioWorklet.prototype.addModule; AudioWorklet.prototype.addModule = async function (u) {
    if (!/keep-worklet/.test(u)) return add.call(this, u);
    const s = (await (await fetch(u)).text()).replace("if (m.stop)", "if (m.bust) this.bust = true; if (m.stop)").replace("if (!this.on) return false;", "if (this.bust) throw new Error('bust'); $&");
    return add.call(this, URL.createObjectURL(new Blob([s], { type: "text/javascript" }))); }; }`);
  await t.switchOn(); await t.keep();
  await t.run(`URL.createObjectURL = () => { throw new Error("no room"); }; 0`); await t.press("sound-save");
  check("the file can't be made: what was kept is still there", await t.until(`/couldn't make the file/.test(document.getElementById("sound-wrong").textContent)`) && await t.run(`!document.getElementById("sound-save").disabled`) && await playing());
  await t.inside(`w.wires[2][1].port.postMessage({ bust: true })`); await t.until(`document.getElementById("sound-wrong").textContent.includes("stopped the recorder")`, 4000);
  check("the recorder breaks: stopped, said, and still there to save", /stopped the recorder/.test(await t.text("sound-wrong")) && /^Stopped/.test(await t.text("sound-state")) && await t.seen("sound-save") && await playing(), await t.text("sound-state"));

  // (It renders as fast as it can, so it's only begun once the listener has all its buffers: an answer to wav() says so)
  // (An offline context is over when it has rendered, and answers no more: what was in the listener's last, unfinished buffer isn't there)
  // a sound known beforehand through the recorder as it is served, at three rates. With it and without it, what comes out is the same
  for (const rate of [44100, 48000, 96000]) {
    const r = await t.run(`(async () => {
      const { Keeper } = await import("/js/keep.js"), frames = ${rate} * 2, tones = [440, 997];
      const render = async (keep) => {
        const ac = new OfflineAudioContext(2, frames, ${rate}), b = ac.createBuffer(2, frames, ${rate}), s = ac.createBufferSource();
        tones.forEach((hz, ch) => { const d = b.getChannelData(ch); for (let i = 0; i < frames; i++) d[i] = 1.1 * Math.sin(2 * Math.PI * hz * i / ${rate}); });
        s.buffer = b; s.start();
        await ac.audioWorklet.addModule("data:text/javascript,registerProcessor('through',class extends AudioWorkletProcessor{process(i,o){i[0].forEach((x,c)=>o[0][c].set(x));return true}})");
        const node = new AudioWorkletNode(ac, "through", { outputChannelCount: [2] });
        s.connect(node); node.connect(ac.destination);
        let k = null; if (keep) { k = new Keeper({ node, ac }); await k.open(); await k.wav(); }
        const out = await ac.startRendering();
        return { out: [0, 1].map((ch) => out.getChannelData(ch)), it: k && await k.wav(), src: b };
      };
      const a = await render(false), b = await render(true), pcm = new Int16Array(await b.it.file.slice(44).arrayBuffer());
      let doubled = 0; for (const ch of [0, 1]) for (let i = 0; i < frames; i++) doubled += a.out[ch][i] !== b.out[ch][i];
      return { doubled, frames: b.it.frames, holes: b.it.holes, loud: b.it.loud, head: [...new Uint8Array(await b.it.file.slice(0, 44).arrayBuffer())], pcm: btoa([...new Uint8Array(pcm.buffer, 0, 80000)].map((x) => String.fromCharCode(x)).join("")),
        end: [...pcm.slice(-2000)] };
    })()`);
    const p = Buffer.from(r.pcm, "base64"), got = new Int16Array(p.buffer.slice(p.byteOffset, p.byteOffset + p.length)), tone = (i, ch) => want(Math.fround(1.1 * Math.sin(2 * Math.PI * [440, 997][ch] * i / rate)));
    const good = got.every((x, i) => x === tone(i >> 1, i & 1)) && r.end.every((x, i) => x === tone(r.frames - 1000 + (i >> 1), i & 1));
    check(`${rate}: a known sound, start and end, clipped where it's over; what is heard is the same with and without`, good && !r.doubled && r.frames > rate * 2 - 4096 && !r.holes && r.loud > 0 && parse(Uint8Array.from([...r.head])).rate === rate, { ...r, pcm: 0, head: 0, end: r.end.slice(-4), good });
  }
} finally {
  await c.close();
  server.closeAllConnections();
  server.close();
}
console.log(fails ? `keeping the sound: ${fails} FAILED` : "keeping the sound: what it played is what you get");
process.exit(fails ? 1 : 0);
