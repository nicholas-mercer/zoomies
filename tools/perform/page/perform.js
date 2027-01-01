// SPDX-License-Identifier: GPL-3.0-only
// The audition page (tools/perform/audition.py): a panel that asks the experimental instrument in the frame for the room and the ending, with a mouse, one finger or a
// keyboard; and the blind pairs. The panel sends controller 20 (the room: 0 back, 1 to 4 how deep) and 21 (127 finish, 0 never mind), as any controller could
// (app/play.h, play_perform). What it shows is what it asked and what the instrument's clock has said since: it cannot look inside.
import { Keeper, howLong } from "./keep.js";

const $ = (id) => document.getElementById(id);
const CC_ROOM = 20, CC_END = 21, BAR = 96, BEAT = 24;            // clocks
const st = { out: null, playing: false, clocks: 0, room: 0, back: 0, end: "", lands: 0, ended: false, held: new Set() };
// (the engine lands on the next bar line that is at least a beat away: music/perform.h. The same sum here, on the clock it sends)
const line = () => { const left = BAR - st.clocks % BAR; return st.clocks + left + (left < BEAT ? BAR : 0); };
const mode = () => document.querySelector("input[name=mode]:checked").value;

function show() {
  const on = !!st.out, can = on && st.playing;
  $("rooms").disabled = $("ends").disabled = !on;
  for (const b of document.querySelectorAll("[data-room]")) { b.setAttribute("aria-pressed", String(st.room === +b.dataset.room)); b.disabled = !can || st.end === "last"; }
  $("back").disabled = !can || !st.room;
  $("finish").disabled = !can || st.end === "last";
  $("finish").setAttribute("aria-pressed", String(!!st.end));
  $("finish").classList.toggle("armed", st.end === "armed");
  $("never").disabled = st.end !== "armed";
  const beats = (to) => Math.max(1, Math.ceil((to - st.clocks) / BEAT));
  $("status").textContent = !on ? "Switch Zoomies on first."
    : st.end === "last" ? "The last notes. PLAY stops them now."
    : st.end === "armed" ? `Finish is armed: it ends at the bar line, in ${beats(st.lands)} ${beats(st.lands) === 1 ? "beat" : "beats"}. Never mind calls it off.`
    : !st.playing ? (st.ended ? "It ended. PLAY goes on from that bar line." : "They are napping. Press PLAY on the instrument.")
    : st.room ? `Room ${st.room}: some of the band wait. The tune plays on.`
    : st.back ? `Everybody is coming back at the bar line, in ${beats(st.back)} ${beats(st.back) === 1 ? "beat" : "beats"}.`
    : "Everybody plays.";
  const beat = Math.floor(st.clocks % BAR / BEAT);
  [...$("beat").children].forEach((s, i) => s.classList.toggle("now", st.playing && i === beat));
}
const send = (cc, v) => { try { st.out.send([0xb0, cc, v]); } catch { /* the instrument has gone: its frame says so */ } };

function room(n) {                                        // 0: everybody back
  if (!st.out || !st.playing || st.end === "last") return;
  if (n === st.room && n) return;
  if (!n && !st.room) return;
  send(CC_ROOM, n);
  if (n) { st.room = n; st.back = 0; } else { st.room = 0; st.back = line(); }
  show();
}
function finish(yes) {
  if (!st.out || !st.playing || st.end === "last" || yes === (st.end === "armed")) return;
  send(CC_END, yes ? 127 : 0);
  st.end = yes ? "armed" : "";
  st.lands = yes ? line() : 0;
  show();
}
function stopped() {                                      // a Stop, or the frame went
  st.ended = st.end === "last";
  Object.assign(st, { playing: false, room: 0, back: 0, end: "", lands: 0 });
  st.held.clear();
  show();
}
function heard({ data }) {
  const s = data[0];
  if (s === 0xfa) { Object.assign(st, { playing: true, clocks: 0, ended: false }); show(); }
  else if (s === 0xfc) stopped();
  else if (s === 0xf8 && st.playing) {
    st.clocks++;
    if (st.back && st.clocks >= st.back) st.back = 0;
    if (st.end === "armed" && st.clocks >= st.lands) { st.end = "last"; st.room = st.back = 0; }
    if (st.clocks % BEAT === 0 || !st.back || st.end) show();
  }
}

// ------------------------------------------------------------------------------------------- a mouse, a finger, a key ---
// One way in for all three: a press and a release. Held: the room is there while something holds it, as deep as the deepest. Latched: a press is the whole gesture
function press(n, by) {
  if (mode() === "hold") { st.held.add(`${by}:${n}`); room(Math.max(...[...st.held].map((h) => +h.split(":")[1]))); }
  else room(st.room === n ? 0 : n);
}
function release(n, by) {
  if (!st.held.delete(`${by}:${n}`) || mode() !== "hold") return;
  room(st.held.size ? Math.max(...[...st.held].map((h) => +h.split(":")[1])) : 0);
}
function letGo() { if (st.held.size) { st.held.clear(); room(0); } }
for (const b of document.querySelectorAll("[data-room]")) {
  const n = +b.dataset.room;
  b.addEventListener("pointerdown", (e) => { if (e.button) return; if (mode() === "hold") b.setPointerCapture(e.pointerId); press(n, "p" + e.pointerId); });
  for (const t of ["pointerup", "pointercancel", "lostpointercapture"]) b.addEventListener(t, (e) => release(n, "p" + e.pointerId));
  // (Enter or Space on a focused button, and a screen reader's click: no pointer came first)
  b.addEventListener("click", (e) => { if (e.detail === 0 && mode() === "latch") press(n, "k"); });
  b.addEventListener("keydown", (e) => { if ((e.key === " " || e.key === "Enter") && !e.repeat && mode() === "hold") { e.preventDefault(); press(n, "b"); } });
  b.addEventListener("keyup", (e) => { if (e.key === " " || e.key === "Enter") release(n, "b"); });
}
$("back").addEventListener("click", () => { st.held.clear(); room(0); });
$("finish").addEventListener("click", () => finish(st.end !== "armed"));
$("never").addEventListener("click", () => finish(false));
for (const r of document.querySelectorAll("input[name=mode]")) r.addEventListener("change", letGo);
addEventListener("keydown", (e) => {
  if (e.repeat || e.ctrlKey || e.metaKey || e.altKey || /^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName) && e.target.type !== "radio" && e.target.type !== "checkbox") return;
  const k = e.key.toLowerCase();
  if (k >= "1" && k <= "4") press(+k, "key");
  else if (k === "0") { st.held.clear(); room(0); }
  else if (k === "f") finish(st.end !== "armed");
  else if (k === "n") finish(false);
});
addEventListener("keyup", (e) => { if (e.key >= "1" && e.key <= "4") release(+e.key, "key"); });
// whatever holds a room is let go of when this page can no longer see the release: another window, another tab. A latched room stays: it was asked to
addEventListener("blur", letGo);
document.addEventListener("visibilitychange", () => { if (document.hidden) letGo(); });

// ------------------------------------------------------------------------------------------- the instrument ---
let sound = null, keeper = null;
addEventListener("zoomies-on", (e) => {
  st.out = e.detail.output;
  e.detail.input.addEventListener("midimessage", heard);
  sound = e.detail.sound;
  $("keep").disabled = !sound;
  Object.assign(st, { playing: true, clocks: 0 });       // (it plays from the moment it is on; its Start comes on the first bar line, and the count is right from there)
  show();
});
const frame = document.querySelector("iframe");
frame.addEventListener("load", () => {
  const body = frame.contentDocument && frame.contentDocument.body;
  if (st.out) { st.out = null; stopped(); }               // (its own Factory reset loads it again)
  if (body) new ResizeObserver(() => { frame.style.height = `${Math.ceil(body.getBoundingClientRect().height) + 8}px`; }).observe(body);
});

// keeping the sound, as the Play page does (site/js/keep.js): the last two minutes, only when asked, and only into a file you save yourself
$("keep-start").addEventListener("click", async () => {
  if (keeper || !sound) return;
  try {
    keeper = new Keeper(sound, () => { keeper = null; $("keep-says").textContent = "It stopped keeping the sound."; $("keep-save").disabled = true; });
    await keeper.open();
    $("keep-start").disabled = true; $("keep-save").disabled = false;
    setInterval(() => { if (keeper) $("keep-says").textContent = `Keeping the sound: ${howLong(keeper.take.seconds)} so far, the last two minutes at most.`; }, 1000);
  } catch { keeper = null; $("keep-says").textContent = "This browser can't keep the sound. Everything else works."; }
});
$("keep-save").addEventListener("click", async () => {
  if (!keeper) return;
  const it = await keeper.wav(), a = document.createElement("a");
  window.lastTake = it;                                   // (tests/perform_test.mjs reads it)
  a.href = URL.createObjectURL(it.file); a.download = "zoomies-little-performance.wav"; a.click();
  setTimeout(() => URL.revokeObjectURL(a.href), 10000);
});

// ------------------------------------------------------------------------------------------- the blind pairs ---
const ASKS = { room: [["do", "Which felt more like something you did on purpose?"], ["tell", "In which could you tell what had been asked for?"], ["rather", "Which would you rather play?"], ["wait", "Did either keep you waiting too long?"]],
  end: [["do", "Which felt more like an ending you chose?"], ["tell", "In which could you tell it was over?"], ["rather", "Which would you rather have under your hand?"], ["wait", "Did either keep you waiting too long?"]] };
let pairs = [], order = {};
const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
function draw(open) {
  $("pairs").replaceChildren(...pairs.map((p) => {
    const sides = order[p.id] ? ["new", "old"] : ["old", "new"];
    const box = el("div", { className: "pair" }, el("h3", {}, `${p.place}: ${p.what === "room" ? "room, and back" : "the end"} `, el("span", {}, `(${p.kind}; bars ${p.bars})`)));
    box.append(el("div", { className: "clips" }, ...sides.map((s, i) => {
      const a = el("audio", { controls: true, preload: "none", src: `clips/${p[s].file}` });
      a.dataset.matched = p[s].matched;
      a.volume = $("matched").checked ? Math.min(1, p[s].matched) : 1;
      return el("div", {}, el("p", {}, `${"XY"[i]}${open ? `: ${p[s].how}` : ""}`), a);
    })));
    const asks = el("div", { className: "asks" });
    for (const [key, text] of ASKS[p.what]) {
      const name = `${p.id}:${key}`, was = saved()[name];
      asks.append(el("div", { role: "group", ariaLabel: text }, el("b", {}, text), ...(key === "wait" ? ["X", "Y", "both", "neither"] : ["X", "Y", "no difference"]).map((v) => {
        const r = el("input", { type: "radio", name, value: v, checked: was === v });
        r.addEventListener("change", () => keepAnswer(name, v));
        return el("label", {}, r, ` ${v}`);
      })));
    }
    box.append(asks);
    if (open) {                                          // what the notes say, which is not whether it is good
      const keys = [...new Set(sides.flatMap((s) => Object.keys(flat(p[s].notes))))];
      box.append(el("table", {}, el("tr", {}, el("th", {}, "What the notes say"), ...sides.map((_, i) => el("th", {}, "XY"[i]))),
        el("tr", {}, el("td", {}, "presses it took"), ...sides.map((s) => el("td", {}, String(p[s].presses)))),
        ...keys.map((k) => el("tr", {}, el("td", {}, k), ...sides.map((s) => el("td", {}, String(flat(p[s].notes)[k] ?? "")))))));
    }
    return box;
  }));
}
const flat = (o, pre = "") => Object.entries(o).reduce((all, [k, v]) => Object.assign(all, v && typeof v === "object" ? flat(v, `${pre}${k}, `) : { [pre + k]: v }), {});
const saved = () => { try { return JSON.parse(sessionStorage.getItem("perform-answers")) || {}; } catch { return {}; } };
function keepAnswer(name, v) { const all = saved(); all[name] = v; try { sessionStorage.setItem("perform-answers", JSON.stringify(all)); } catch { /* a private window: they stay on the page */ } }
$("matched").addEventListener("change", () => { for (const a of document.querySelectorAll("audio")) a.volume = $("matched").checked ? Math.min(1, +a.dataset.matched) : 1; });
$("reveal").addEventListener("click", () => { draw(true); $("told").textContent = "Shown. Your answers are as you gave them."; });
$("answers").addEventListener("click", () => {
  // X and Y turned back into what they were, with the order that was shown: a file on this computer, and nowhere else
  const given = saved(), out = { seed: window.clipsSeed, when: new Date().toISOString(), matched_loudness: $("matched").checked, answers: pairs.map((p) => ({ pair: p.id, x_was: order[p.id] ? "new" : "old",
    ...Object.fromEntries(ASKS[p.what].map(([k]) => { const v = given[`${p.id}:${k}`]; return [k, v === "X" ? (order[p.id] ? "new" : "old") : v === "Y" ? (order[p.id] ? "old" : "new") : v ?? null]; })) })) };
  const a = el("a", { href: URL.createObjectURL(new Blob([JSON.stringify(out, null, 1)], { type: "application/json" })), download: "little-performance-answers.json" });
  a.click();
  $("told").textContent = "Saved to a file on this computer. Nothing was sent.";
});
fetch("clips.json").then((r) => r.json()).then((c) => {
  pairs = c.pairs; window.clipsSeed = c.seed;
  const coin = crypto.getRandomValues(new Uint8Array(pairs.length));
  pairs.forEach((p, i) => { order[p.id] = coin[i] & 1; });
  draw(false);
}, () => { $("pairs").replaceChildren(el("p", {}, "No clips here yet: python3 tools/perform/audition.py")); });
show();
