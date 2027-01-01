// SPDX-License-Identifier: GPL-3.0-only
// The audition page of borrow my groove (tools/groove/audition.py, docs/borrow-my-groove/README.md), in a throwaway, muted Chrome: who answers chosen with a mouse and with
// keys, a rhythm tapped on the pad with a mouse, with Space and with a made-up finger, and held against what the experimental instrument in the frame then sends over MIDI;
// a tap over the answer; Leave; and the blind clips. A made-up finger in a desktop Chrome is not a phone, and none of this is a screen reader, an FM-1 or anybody listening.
//   python3 tools/groove/audition.py --build && node tests/groove_test.mjs        (Node 22 and Chrome; CHROME=/path/to/it)
import { existsSync, readFileSync } from "node:fs";
import { serve, chrome, pause } from "../tools/measure_site.mjs";

const root = new URL("..", import.meta.url).pathname, dir = `${root}app/build/groove/audition`;
const where = process.env.CHROME || ["/Applications/Google Chrome.app/Contents/MacOS/Google Chrome", "/usr/bin/google-chrome"].find(existsSync);
if (!where || !existsSync(`${dir}/clips.json`)) {
  console.log(`the audition page: NOT TESTED, ${where ? "it isn't built (python3 tools/groove/audition.py --build)" : "there is no Chrome here (CHROME=/path/to/it)"}`);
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
  t.at = async (sel) => { const r = await t.run(`(() => { const e = document.querySelector('${sel}'); e.scrollIntoView({ block: "center" }); const r = e.getBoundingClientRect(); return [r.x + r.width / 2, r.y + r.height / 2]; })()`); await pause(50); return r; };
  t.mouse = async (sel) => { const [x, y] = await t.at(sel); for (const type of ["mousePressed", "mouseReleased"]) { await t.cdp("Input.dispatchMouseEvent", { type, x, y, button: "left", buttons: type === "mousePressed" ? 1 : 0, clickCount: 1 }); await pause(60); } };
  t.finger = async (sel) => { const [x, y] = await t.at(sel); for (const type of ["touchStart", "touchEnd"]) { await t.cdp("Input.dispatchTouchEvent", { type, touchPoints: type === "touchEnd" ? [] : [{ x, y, id: 1 }] }); await pause(60); } };
  t.key = async (k) => { for (const type of ["keyDown", "keyUp"]) { await t.cdp("Input.dispatchKeyEvent", { type, key: k, code: k === " " ? "Space" : `Digit${k}`, windowsVirtualKeyCode: k.charCodeAt(0), ...(type === "keyDown" ? { text: k } : {}) }); await pause(60); } };
  t.sent = () => t.run("window.sent.splice(0)");
  t.on_ = async () => { await t.until(`document.querySelector("iframe").contentDocument?.getElementById("go")`); await t.inside(`d.getElementById("go").click()`); return t.until(`!document.getElementById("ways").disabled && window.midi`); };
  // a rhythm: taps so many milliseconds apart, by whatever presses
  t.taps = async (press, gaps) => { for (const g of gaps) { await press(); await pause(g); } };
  await t.until(`document.readyState === "complete" && document.getElementById("which").querySelectorAll("audio").length`);
  return t;
}
const same = (a, b) => JSON.stringify(a) === JSON.stringify(b);
const answering = `/playing your rhythm/.test(document.getElementById("turn-big").textContent)`;
const listening = `/Tap a rhythm|Listening/.test(document.getElementById("turn-big").textContent)`;

// ------------------------------------------------------------------------------------------------------ a mouse ---
let t = await open(false);
check("it says what it is, on the page and in the instrument's frame", /EXPERIMENTAL, not a release/.test(await t.run(`document.querySelector(".flag").textContent`)) && /EXPERIMENTAL, not a release: ZOOMIES TRIAL groove/.test(await t.inside(`return d.getElementById("trial").textContent`)));
check("before it is on: nothing can be asked, and it says why", await t.run(`document.getElementById("ways").disabled && document.getElementById("taps").disabled`) && /Switch Zoomies on first/.test(await t.text("status")));
check("switched on: the panel wakes, nothing is asked for yet, and there is nothing to leave", await t.on_() && /Choose who answers/.test(await t.text("status")) && await t.run(`document.getElementById("leave").disabled`), await t.text("status"));
check("the band is in: three of them or more have played", await t.until(`new Set(midi.filter((m) => (m[1] & 0xf0) === 0x90 && m[3]).map((m) => m[1] & 15)).size >= 3`, 40000));
await t.mouse('[data-way="1"]');
check("a click on the low one: controller 22 at 1, once, and the page says whose turn it is", same(await t.sent(), [[0xb0, 22, 1]]) && await t.until(listening, 3000) && /your turn/.test(await t.text("status")) && await t.run(`document.querySelector('[data-way="1"]').getAttribute("aria-pressed")`) === "true", await t.text("status"));
await t.taps(() => t.mouse("#pad"), [250, 400, 250, 400]);
check("four clicks on the pad are four taps, counted by the instrument", await t.until(`/Listening: 4 taps/.test(document.getElementById("turn-big").textContent) || ${answering}`, 3000), await t.text("turn-big"));
check("and at a bar line it is the band's turn: the page says who plays it and for how long", await t.until(answering, 9000) && /Given back in \d bars?/.test(await t.text("turn-small")), await t.text("turn-small"));
await t.mouse("#pad");
check("a tap over the answer: it is your turn again at once", await t.until(listening, 1500), await t.text("turn-big"));
await t.mouse("#leave");
check("Leave: controller 22 at 0, and the page is as it was before", same((await t.sent()).filter((m) => m[1] === 22), [[0xb0, 22, 0]]) && await t.until(`/Choose who answers/.test(document.getElementById("status").textContent)`, 3000) && await t.run(`document.getElementById("leave").disabled`), await t.text("status"));

// -------------------------------------------------------------------------------------------------------- keys ---
await t.run(`document.activeElement.blur()`);
await t.key("2");
check("the 2 key: controller 22 at 2", same((await t.sent()).filter((m) => m[1] === 22), [[0xb0, 22, 2]]) && await t.until(listening, 3000), await t.text("status"));
await t.taps(() => t.key(" "), [250, 400, 250, 400]);
check("Space four times: the tune's holder answers", await t.until(answering, 9000), await t.text("turn-big"));
await t.key("0");
check("the 0 key leaves", same((await t.sent()).filter((m) => m[1] === 22), [[0xb0, 22, 0]]) && await t.until(`/Choose who answers/.test(document.getElementById("status").textContent)`, 3000));
await t.close();

// ------------------------------------------------------------------------------------------------------ a finger ---
t = await open(true);
check("at a phone's size: switched on", await t.on_());
await t.finger('[data-way="1"]');
check("a finger on the low one: controller 22 at 1", same((await t.sent()).filter((m) => m[1] === 22), [[0xb0, 22, 1]]) && await t.until(listening, 3000), await t.text("status"));
await t.taps(() => t.finger("#pad"), [250, 400, 250, 400]);
check("four touches on the pad: answered", await t.until(answering, 9000), await t.text("turn-big"));
check("and nothing is left held down", !(await t.run(`document.getElementById("pad").classList.contains("down")`)));

// ------------------------------------------------------------------------------------------------- the blind clips ---
const clips = JSON.parse(readFileSync(`${dir}/clips.json`, "utf8")), text = JSON.stringify(clips);
check("the clips' list does not say which is which, and the key is beside the page", !/today|experiment|shuffled|control"\s*:\s*"/i.test(text.replace(/"(id|place|kind)":"[^"]*"/g, "")) && existsSync(`${dir}/key/key.json`));
const n = await t.run(`document.querySelectorAll("audio").length`), ok = await t.run(`Promise.all([...document.querySelectorAll("audio")].slice(0, 6).map((a) => fetch(a.src, { method: "HEAD" }).then((r) => r.ok))).then((v) => v.every(Boolean))`);
check(`the clips are there to be played: ${n} players, and the first six load`, n >= 20 && ok, n);
await t.run(`document.getElementById("reveal").click()`);
check("Show which was which says so, only when asked", await t.until(`/Shown/.test(document.getElementById("told").textContent)`, 3000));

await t.close();
await c.close(); server.close();
console.log(fails ? `the audition page: ${fails} FAILED` : "the audition page: as it should be");
process.exit(fails ? 1 : 0);
