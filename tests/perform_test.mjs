// SPDX-License-Identifier: GPL-3.0-only
// The audition page of the room and the ending (tools/perform/audition.py, docs/little-performance/README.md), in a throwaway, muted Chrome: its panel pressed with a mouse,
// with keys and with a finger, each by itself, and held against what the experimental instrument in the frame then sends over MIDI; an ending kept as sound; and the blind pairs.
// A made-up finger in a desktop Chrome is not a phone, and none of this is a screen reader or an FM-1.
//   python3 tools/perform/audition.py --build && node tests/perform_test.mjs        (Node 22 and Chrome; CHROME=/path/to/it)
import { existsSync } from "node:fs";
import { serve, chrome, pause } from "../tools/measure_site.mjs";

const root = new URL("..", import.meta.url).pathname, dir = `${root}app/build/perform/audition`;
const where = process.env.CHROME || ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(existsSync);
if (!where || !existsSync(`${dir}/clips.json`)) {
  console.log(`the audition page: NOT TESTED, ${where ? "it isn't built (python3 tools/perform/audition.py --build)" : "there is no Chrome here (CHROME=/path/to/it)"}`);
  process.exit(process.env.CI ? 1 : 0);
}
process.env.CHROME = where;
let fails = 0;
const check = (what, ok, got = "") => { console.log(`  ${ok ? "ok  " : "FAIL"} ${what}${ok || got === "" ? "" : `: ${JSON.stringify(got)}`}`); fails += !ok; };
// everything the instrument sends and everything the page sends it, with the time
const EARS = `if (self === top) addEventListener("zoomies-on", (e) => { window.midi = []; window.sent = [];
  e.detail.input.addEventListener("midimessage", (m) => { if (m.data[0] !== 0xf8) midi.push([performance.now(), ...m.data]); });
  const send = e.detail.output.send; e.detail.output.send = (d) => { sent.push([...d]); return send(d); }; }, true);`;
const server = await serve(dir), base = `http://127.0.0.1:${server.address().port}`, c = await chrome();

async function open(phone) {
  const t = await c.tab(phone ? { width: 390, height: 844, phone: true } : { width: 1280, height: 900 });
  await t.cdp("Emulation.setFocusEmulationEnabled", { enabled: true });
  await t.cdp("Page.addScriptToEvaluateOnNewDocument", { source: EARS });
  await t.cdp("Page.navigate", { url: `${base}/` });
  t.until = async (what, ms = 15000) => { for (const end = Date.now() + ms; Date.now() < end; await pause(25)) if (await t.run(`!!(${what})`).catch(() => false)) return true; return false; };
  t.text = (id) => t.run(`document.getElementById("${id}").textContent`);
  t.inside = (js) => t.run(`((d, w) => { ${js} })(document.querySelector("iframe").contentDocument, document.querySelector("iframe").contentWindow)`);
  t.at = async (sel) => { const r = await t.run(`(() => { const e = document.querySelector('${sel}'); e.scrollIntoView({ block: "center" }); const r = e.getBoundingClientRect(); return [r.x + r.width / 2, r.y + r.height / 2, r.width, r.height]; })()`); await pause(50); return r; };
  t.mouse = async (sel, what = ["mousePressed", "mouseReleased"]) => { const [x, y] = await t.at(sel); for (const type of what) await t.cdp("Input.dispatchMouseEvent", { type, x, y, button: "left", buttons: type === "mousePressed" ? 1 : 0, clickCount: 1 }); };
  t.finger = async (sel, what = ["touchStart", "touchEnd"]) => { const [x, y] = await t.at(sel); for (const type of what) await t.cdp("Input.dispatchTouchEvent", { type, touchPoints: type === "touchEnd" ? [] : [{ x, y, id: 1 }] }); };
  t.key = async (k, what = ["keyDown", "keyUp"]) => { for (const type of what) await t.cdp("Input.dispatchKeyEvent", { type, key: k, code: /\d/.test(k) ? `Digit${k}` : `Key${k.toUpperCase()}`, windowsVirtualKeyCode: k.toUpperCase().charCodeAt(0), ...(type === "keyDown" ? { text: k } : {}) }); };
  t.sent = () => t.run("window.sent.splice(0)");
  t.on_ = async () => { await t.until(`document.querySelector("iframe").contentDocument?.getElementById("go")`); await t.inside(`d.getElementById("go").click()`); return t.until(`!document.getElementById("rooms").disabled && window.midi`); };
  // who plays: the channels with a note-on in the last so many milliseconds
  t.who = (ms) => t.run(`[...new Set(midi.filter((m) => m[0] > performance.now() - ${ms} && (m[1] & 0xf0) === 0x90 && m[3]).map((m) => m[1] & 15))].sort()`);
  await t.until(`document.readyState === "complete" && document.getElementById("pairs").children.length`);
  return t;
}
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);

// ------------------------------------------------------------------------------------------------------ a mouse ---
let t = await open(false);
check("it says what it is, on the page and in the instrument's frame", /EXPERIMENTAL, not a release/.test(await t.run(`document.querySelector(".flag").textContent`)) && /EXPERIMENTAL, not a release: ZOOMIES TRIAL perform/.test(await t.inside(`return d.getElementById("trial").textContent`)));
check("before it is on: nothing can be asked, and it says why", await t.run(`document.getElementById("rooms").disabled && document.getElementById("ends").disabled`) && /Switch Zoomies on first/.test(await t.text("status")));
check("switched on: the panel wakes", await t.on_() && /Everybody plays/.test(await t.text("status")), await t.text("status"));
check("the band is in: three of them or more have played", await t.until(`new Set(midi.filter((m) => (m[1] & 0xf0) === 0x90 && m[3]).map((m) => m[1] & 15)).size >= 3`, 40000));
await pause(4200);
const before = await t.who(4000);
await t.mouse('[data-room="4"]');
check("a click on Room 4: controller 20 at 4, once, and the button and the words say so", same(await t.sent(), [[0xb0, 20, 4]]) && await t.run(`document.querySelector('[data-room="4"]').getAttribute("aria-pressed")`) === "true" && /Room 4/.test(await t.text("status")), await t.text("status"));
await pause(6500);                       // (over the bar line, and then two bars of it)
const during = await t.who(4000);
check("and what is then heard over MIDI: fewer play than before, somebody still does", during.length >= 1 && during.length < before.length && during.every((ch) => before.includes(ch)), { before, during });
await t.mouse('[data-room="4"]');
check("the same button again is everybody back: controller 20 at 0, and it says when", same(await t.sent(), [[0xb0, 20, 0]]) && /coming back at the bar line, in \d beats?/.test(await t.text("status")), await t.text("status"));
check("within two bars the words are Everybody plays", await t.until(`/Everybody plays/.test(document.getElementById("status").textContent)`, 5000));
check("and somebody who waited plays again", await t.until(`new Set(midi.filter((m) => m[0] > performance.now() - 6000 && (m[1] & 0xf0) === 0x90 && m[3]).map((m) => m[1] & 15)).size > ${during.length}`, 20000), [during, await t.who(6000)]);
await t.mouse("#back");
check("Everybody back with nobody waiting: nothing is sent", same(await t.sent(), []));

// ------------------------------------------------------------------------------------------------------- keys ---
await t.run(`document.getElementById("back").blur(); document.body.focus(); 0`);
await t.key("3");
check("the 3 key: Room 3, and it stays when the key is let go", same(await t.sent(), [[0xb0, 20, 3]]) && /Room 3/.test(await t.text("status")));
await t.key("0");
check("the 0 key: back", same(await t.sent(), [[0xb0, 20, 0]]));
await t.run(`document.querySelector('input[value="hold"]').click()`);
await t.key("2", ["keyDown"]);
check("only while held: 2 down is Room 2", same(await t.sent(), [[0xb0, 20, 2]]) && /Room 2/.test(await t.text("status")));
await t.key("4", ["keyDown"]); await t.key("4", ["keyUp"]);
check("a deeper one on top, and off again: Room 4, then Room 2", same(await t.sent(), [[0xb0, 20, 4], [0xb0, 20, 2]]));
await t.key("2", ["keyUp"]);
check("let go: back", same(await t.sent(), [[0xb0, 20, 0]]));
await t.key("1", ["keyDown"]);
await t.run(`dispatchEvent(new Event("blur")); 0`);
check("held, and the window loses the keyboard: back, by itself", same(await t.sent(), [[0xb0, 20, 1], [0xb0, 20, 0]]));
await t.key("1", ["keyUp"]);
check("and the key coming up afterwards sends nothing", same(await t.sent(), []));
await t.key("f");
check("F: controller 21 at 127, and it says armed, at the bar line, and how to call it off", same(await t.sent(), [[0xb0, 21, 127]]) && /armed.*bar line.*Never mind/.test(await t.text("status")) && !await t.run(`document.getElementById("never").disabled`), await t.text("status"));
await t.key("n");
check("N: controller 21 at 0, and it plays on", same(await t.sent(), [[0xb0, 21, 0]]) && await t.until(`/Everybody plays/.test(document.getElementById("status").textContent)`, 5000));
await pause(5000);
check("five seconds later it still plays: no Stop came", !await t.run(`midi.some((m) => m[1] === 0xfc)`));

// ------------------------------------------------------------------------------------- an ending, and its sound ---
await t.run(`document.querySelector('input[value="latch"]').click(); document.getElementById("keep-start").click()`);
check("keeping the sound starts", await t.until(`!document.getElementById("keep-save").disabled`));
await pause(1500);
const mark = await t.run("midi.length");
await t.mouse("#finish");
check("a click on Finish: armed", same(await t.sent(), [[0xb0, 21, 127]]) && /armed/.test(await t.text("status")));
check("it ends by itself: a Stop, within a few bars", await t.until(`midi.slice(${mark}).some((m) => m[1] === 0xfc)`, 15000));
await pause(300);
const end = await t.run(`midi.slice(${mark}).map((m) => m.slice(1))`), stop = end.findIndex((m) => m[0] === 0xfc), on = new Set();
let late = 0;
end.forEach((m, i) => { const k = `${m[0] & 15}:${m[1]}`; if ((m[0] & 0xf0) === 0x90 && m[2]) { on.add(k); late += i > stop; } else if ((m[0] & 0xf0) === 0x80 || (m[0] & 0xf0) === 0x90) { if (i < stop) on.delete(k); }
  else if ((m[0] & 0xf0) === 0xb0 && m[1] === 123 && i < stop) for (const x of [...on]) if (x.startsWith(`${m[0] & 15}:`)) on.delete(x); });
check("one Stop, no note after it, and every note that was on was let go before it", end.filter((m) => m[0] === 0xfc).length === 1 && !late && !on.size, { late, on: [...on] });
check("the page says it ended, and what PLAY will do; nothing more can be asked", /It ended\. PLAY goes on from that bar line/.test(await t.text("status")) && await t.run(`document.getElementById("finish").disabled && document.querySelector('[data-room="1"]').disabled`), await t.text("status"));
await pause(2500);
await t.run(`document.getElementById("keep-save").click()`);
check("the sound can be saved", await t.until("window.lastTake"));
const take = await t.run(`lastTake.file.arrayBuffer().then((b) => { const p = new Int16Array(b.slice(44)), r = lastTake.rate, peak = (a, z) => { let m = 0; for (let i = Math.max(0, a * 2); i < z * 2; i++) m = Math.max(m, Math.abs(p[i])); return m; };
  return { seconds: lastTake.seconds, holes: lastTake.holes ?? 0, all: peak(0, p.length / 2), last: peak(p.length / 2 - r / 4, p.length / 2) }; })`);
check("the take runs through the ending and past it, whole: the music is in it, and its last quarter of a second is far quieter than its loudest", take.seconds > 6 && take.all > 1500 && take.last < take.all / 4, take);
await t.inside(`w.eval("holdDown('test', 'btn', buttons.PLAY.bit)"); setTimeout(() => w.eval("letGo('test')"), 120)`);
check("PLAY on the instrument: a Start, and the panel is back", await t.until(`midi.at(-1) && midi.slice(${mark}).some((m) => m[1] === 0xfa) && /Everybody plays/.test(document.getElementById("status").textContent)`, 8000), await t.text("status"));
await t.mouse("#finish");
await pause(150);
await t.inside(`w.eval("holdDown('test', 'btn', buttons.PLAY.bit)"); setTimeout(() => w.eval("letGo('test')"), 120)`);
check("Finish, and PLAY before it lands: stopped at once, and it does not say it ended", await t.until(`/napping/.test(document.getElementById("status").textContent)`, 1500), await t.text("status"));

// ------------------------------------------------------------------------------------------- the blind pairs ---
const pairs = await t.run(`[...document.querySelectorAll(".pair")].map((p) => [p.querySelector("h3").textContent, [...p.querySelectorAll("audio")].map((a) => a.getAttribute("src")), p.querySelectorAll('input[type="radio"]').length, p.querySelector("table") ? 1 : 0, [...p.querySelectorAll(".clips p")].map((x) => x.textContent)])`);
check("six pairs: a rhythmic place, one led by the bass and a sparse one, each with a room and an ending; two clips and four questions each; X and Y say nothing yet",
  pairs.length === 6 && ["LASER POINTER", "UNDER THE SOFA", "RAINY WINDOW"].every((n) => pairs.filter((p) => p[0].startsWith(n)).length === 2) && pairs.every((p) => p[1].length === 2 && p[2] === 13 && !p[3] && same(p[4], ["X", "Y"])), pairs);
const sizes = await t.run(`Promise.all([...document.querySelectorAll("audio")].map((a) => fetch(a.src).then((r) => r.ok ? r.arrayBuffer() : new ArrayBuffer(0)).then((b) => b.byteLength)))`);
check("every clip is there", sizes.length === 12 && sizes.every((n) => n > 500000), sizes);
await t.run(`document.getElementById("matched").click()`);
const vols = await t.run(`[...document.querySelectorAll(".pair")].map((p) => [...p.querySelectorAll("audio")].map((a) => a.volume))`);
check("at the same loudness: in each pair one clip is turned down and the other is left alone", vols.every((v) => Math.max(...v) === 1 && Math.min(...v) < 1 && Math.min(...v) > 0.5), vols);
await t.run(`document.querySelector('.pair input[value="X"]').click(); document.getElementById("reveal").click()`);
check("shown: each says what it was, with what the notes say, and the answer given stays", await t.run(`[...document.querySelectorAll(".pair")].every((p) => p.querySelector("table") && /today/.test(p.textContent) && /ROOM \\d|FINISH/.test(p.textContent)) && document.querySelector('.pair input[value="X"]').checked`));
await t.close();

// --------------------------------------------------------------------------------------------------- a finger ---
t = await open(true);
check("as wide as a phone: nothing of the page hangs out sideways, and every button of the panel is 44 px or more", await t.run(`document.documentElement.scrollWidth <= innerWidth + 1 && [...document.querySelectorAll("#panel button")].every((b) => b.getBoundingClientRect().height >= 44)`),
  await t.run(`[document.documentElement.scrollWidth, innerWidth]`));
check("switched on", await t.on_());
await t.finger('[data-room="2"]');
check("a tap on Room 2: asked once, and it stays", same(await t.sent(), [[0xb0, 20, 2]]) && /Room 2/.test(await t.text("status")), await t.text("status"));
await t.finger('[data-room="2"]');
check("a second tap: back", same(await t.sent(), [[0xb0, 20, 0]]));
await t.run(`document.querySelector('input[value="hold"]').click()`);
await t.finger('[data-room="3"]', ["touchStart"]);
await pause(400);
check("only while held: a finger down is Room 3", same(await t.sent(), [[0xb0, 20, 3]]) && /Room 3/.test(await t.text("status")));
await t.finger('[data-room="3"]', ["touchEnd"]);
check("the finger up: back", same(await t.sent(), [[0xb0, 20, 0]]));
await t.finger("#finish");
check("a tap on Finish arms it, a tap on Never mind calls it off", same(await t.sent(), [[0xb0, 21, 127]]) && (await t.finger("#never"), same(await t.sent(), [[0xb0, 21, 0]])));
await t.close();
await c.close(); server.close();
console.log(fails ? `the audition page: ${fails} FAILED` : "the audition page: a mouse, keys and a finger each ask what they say and no more; an ending is one Stop after the last note is let go, and is in the sound that is kept; six blind pairs");
process.exit(fails ? 1 : 0);
