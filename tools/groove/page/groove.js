// SPDX-License-Identifier: GPL-3.0-only
// The audition page (tools/groove/audition.py): a pad to tap, two buttons that ask who answers, and the blind listening. The buttons send controller 22 (0 leave, 1 the
// low pattern, 2 the tune), as any controller could (app/play.h, play_groove); the pad presses one of the instrument's own white keys through the one bridge a page has to
// it (site/js/bridge.js). What is shown is what the instrument said of itself a moment ago (app/web.c, zoomies_now: "groove"), never what this page remembers having asked.
import { Bridge } from "./bridge.js";

const $ = (id) => document.getElementById(id);
const CC_GROOVE = 22, KEY = 5;                            // (the sixth white key: which one makes no difference to a rhythm)
const bridge = new Bridge();
let out = null;

function show() {
  const now = bridge.now, on = bridge.phase === "on" && !!out, g = now && now.groove, playing = !!(now && now.on), yarn = !!now && now.white === "yarn";
  $("ways").disabled = !on || !g || !playing;
  $("taps").disabled = !on || !g || !playing || !yarn;
  $("leave").disabled = !g || !g.state;
  for (const b of document.querySelectorAll("[data-way]")) b.setAttribute("aria-pressed", String(!!g && g.state > 0 && g.way === +b.dataset.way));
  $("status").textContent = !on ? "Switch Zoomies on first."
    : !now ? "Waiting for the instrument to say how it is."
    : !g ? "This is not the experimental build: it has no borrow my groove."
    : !playing ? "They are napping. Press PLAY on the instrument."
    : !g.state ? "Choose who answers, then tap a rhythm."
    : !yarn ? "The white keys do something else on this page of the instrument. Press HOME there to tap."
    : g.state === 1 ? "It is your turn." : "The band's turn.";
  const turn = $("turn");
  turn.className = g && playing && g.state === 1 ? "yours" : g && playing && g.state === 2 ? "theirs" : "";
  let big = "", small = "";
  if (g && playing && g.state) {
    const name = g.who, abed = !g.can;          // (in bed, or waiting for the room: the instrument says which pet it is, and whether it may)
    if (g.state === 1) {
      big = g.taps ? `Listening: ${g.taps} ${g.taps === 1 ? "tap" : "taps"} so far.` : "Tap a rhythm. Take your time.";
      small = abed ? `${name} is in bed or waiting for the room, so nobody will answer.`
        : `Three taps or more, then leave the end of the bar free: ${name} answers on the bar line.`;
    } else {
      big = abed ? `${name} is in bed or waiting: nobody is answering.` : `${name} is playing your rhythm.`;
      small = `${g.n} ${g.n === 1 ? "step" : "steps"} over ${g.bars === 2 ? "two bars" : "one bar"}. Given back in ${g.left} ${g.left === 1 ? "bar" : "bars"}. Tap, and it is your turn again.`;
    }
  }
  $("turn-big").textContent = big;
  $("turn-small").textContent = small;
  const beat = now ? now.beat : 0;
  [...$("beat").children].forEach((s, i) => s.classList.toggle("now", playing && i === beat - 1));
}

function ask(way) {
  if (!out || !bridge.now || !bridge.now.on) return;
  try { out.send([0xb0, CC_GROOVE, way]); } catch { /* the instrument has gone: its frame says so */ }
}
for (const b of document.querySelectorAll("[data-way]")) b.addEventListener("click", () => ask(+b.dataset.way));
$("leave").addEventListener("click", () => ask(0));

// ------------------------------------------------------------------------------------------- the pad: a finger, a mouse, a key ---
const pad = $("pad");
function down(by) {
  if ($("taps").disabled || !bridge.about) return;
  if (bridge.hold(by, { keys: 2 ** bridge.about.white[KEY] })) pad.classList.add("down");
}
function up(by) {
  bridge.release(by);
  if (!bridge.holding("pointer") && !bridge.holding("space")) pad.classList.remove("down");
  setTimeout(() => { if (!bridge.holding("pointer") && !bridge.holding("space")) pad.classList.remove("down"); }, 80);
}
pad.addEventListener("pointerdown", (e) => { if (e.button) return; pad.setPointerCapture(e.pointerId); down("pointer"); });
for (const t of ["pointerup", "pointercancel", "lostpointercapture"]) pad.addEventListener(t, () => up("pointer"));
pad.addEventListener("click", (e) => { if (e.detail === 0) { down("space"); setTimeout(() => up("space"), 60); } });       // (a screen reader's press: no pointer came first)
addEventListener("keydown", (e) => {
  if (e.repeat || e.ctrlKey || e.metaKey || e.altKey || /^(INPUT|TEXTAREA|SELECT)$/.test(e.target.tagName)) return;
  if (e.key === " ") { e.preventDefault(); down("space"); }
  else if (e.key === "1" || e.key === "2") ask(+e.key);
  else if (e.key === "0") ask(0);
});
addEventListener("keyup", (e) => { if (e.key === " ") { e.preventDefault(); up("space"); } });
bridge.addEventListener("letgo", () => pad.classList.remove("down"));

// ------------------------------------------------------------------------------------------- the instrument ---
const frame = document.querySelector("iframe");
let unwatch = null;
bridge.addEventListener("change", show);
addEventListener("zoomies-on", (e) => {
  out = e.detail.output;
  bridge.on(e.detail.sound);
  if (unwatch) unwatch();
  unwatch = bridge.watch();
  show();
});
function framed() {
  const body = frame.contentDocument && frame.contentDocument.body;
  if (out) { out = null; bridge.off(); }                  // (its own Factory reset loads it again)
  bridge.frame(frame);
  if (body) new ResizeObserver(() => { frame.style.height = `${Math.ceil(body.getBoundingClientRect().height) + 8}px`; }).observe(body);
  show();
}
frame.addEventListener("load", framed);
if (frame.contentDocument && frame.contentDocument.readyState === "complete") framed();

// ------------------------------------------------------------------------------------------- listening blind ---
const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
const saved = () => { try { return JSON.parse(sessionStorage.getItem("groove-answers")) || {}; } catch { return {}; } };
function keepAnswer(name, v) { const all = saved(); all[name] = v; try { sessionStorage.setItem("groove-answers", JSON.stringify(all)); } catch { /* a private window: they stay on the page */ } }
let clips = null, key = null;
function player(c, label) {
  const a = el("audio", { controls: true, preload: "none", src: `clips/${c.file}` });
  a.dataset.matched = c.matched ?? 1;
  a.volume = $("matched").checked ? Math.min(1, +a.dataset.matched) : 1;
  return el("div", {}, el("p", {}, el("b", {}, label), key ? `: ${key.files[c.file]}` : ""), a);
}
function question(id, text, choices) {
  const name = `${id}:${text}`, was = saved()[name];
  return el("div", { role: "group", ariaLabel: text }, el("b", {}, text), ...choices.map((v) => {
    const r = el("input", { type: "radio", name, value: v, checked: was === v });
    r.addEventListener("change", () => keepAnswer(name, v));
    return el("label", {}, r, ` ${v}`);
  }));
}
const ASK = {
  which: [["Which rhythm did the band's four bars come from?", ["1", "2", "3", "can't tell"]], ["How sure are you?", ["sure", "a guess"]]],
  control: [["Which band is answering the rhythm you heard first?", ["X", "Y", "can't tell"]]],
  feel: [["Which feels more like an answer to the taps?", ["X", "Y", "no difference"]], ["Which leaves more room?", ["X", "Y", "no difference"]], ["Which would you rather go on playing with?", ["X", "Y", "neither", "either"]]],
  session: [["In which could you hear that the band had listened?", ["X", "Y", "both", "neither"]], ["Which would you rather go on playing with?", ["X", "Y", "neither", "either"]], ["Did either get in the hand's way?", ["X", "Y", "both", "neither"]]],
};
const told = (id) => key ? el("p", { className: "key" }, Object.entries(key.items[id]).map(([k, v]) => `${k}: ${v}`).join("; ")) : "";
function draw() {
  if (!clips) return;
  const item = (p, n, ...kids) => el("div", { className: "item" }, el("h3", {}, `${n}. ${p.place} `, el("span", {}, `(${p.kind})`)), ...kids, el("div", { className: "asks" }, ...ASK[p.id.split("-")[0]].map(([t, c]) => question(p.id, t, c))), told(p.id));
  $("which").replaceChildren(...clips.which.map((p, i) => item(p, i + 1, el("div", { className: "clips" }, player(p.clip, "The band")), el("div", { className: "clips" }, ...p.cues.map((c, k) => player(c, `Rhythm ${k + 1}`))))));
  $("control").replaceChildren(...clips.control.map((p, i) => item(p, i + 1, el("div", { className: "clips" }, player(p.cue, "The rhythm")), el("div", { className: "clips" }, ...p.clips.map((c, k) => player(c, "XY"[k]))))));
  $("feel").replaceChildren(...clips.feel.map((p, i) => item(p, i + 1, el("div", { className: "clips" }, ...p.clips.map((c, k) => player(c, "XY"[k]))))));
  $("session").replaceChildren(item(clips.session, 1, el("p", {}, clips.session.what), el("div", { className: "clips" }, ...clips.session.clips.map((c, k) => player(c, "XY"[k])))));
}
$("matched").addEventListener("change", () => { for (const a of document.querySelectorAll("audio")) a.volume = $("matched").checked ? Math.min(1, +a.dataset.matched) : 1; });
const theKey = () => key ? Promise.resolve(key) : fetch("key/key.json").then((r) => r.json()).then((k) => { key = k; return k; });
$("reveal").addEventListener("click", () => theKey().then(() => { draw(); $("told").textContent = "Shown. Your answers are as you gave them."; }, () => { $("told").textContent = "The key is not here: python3 tools/groove/audition.py"; }));
$("answers").addEventListener("click", async () => {
  // the answers as they were given, and beside them what each thing was: a file on this computer, and nowhere else. Saving does not show the key on the page
  let k = null;
  try { k = key || await (await fetch("key/key.json")).json(); } catch { /* saved without it: the seed says which key it was */ }
  const given = saved(), file = { seed: clips && clips.seed, when: new Date().toISOString(), matched_loudness: $("matched").checked, notes: $("notes").value, answers: given, key: k && k.items };
  const a = el("a", { href: URL.createObjectURL(new Blob([JSON.stringify(file, null, 1)], { type: "application/json" })), download: "borrow-my-groove-answers.json" });
  a.click();
  $("told").textContent = "Saved to a file on this computer. Nothing was sent.";
});
fetch("clips.json").then((r) => r.json()).then((c) => { clips = c; draw(); }, () => { $("which").replaceChildren(el("p", {}, "No clips here yet: python3 tools/groove/audition.py")); });
show();
