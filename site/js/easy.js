// SPDX-License-Identifier: GPL-3.0-only
// The Play page's other view of the one Zoomies in its frame: big controls, in plain words, for a thumb, a mouse or a keyboard (docs/contracts/browser.md).
// It is a way of pressing the instrument's own keys, buttons and knobs (site/js/bridge.js), and of saying what the instrument says of itself. Nothing on it is
// remembered here: every label, number and pressed state is drawn from bridge.now, so what the panel, a controller or a clock did meanwhile is what it shows.
// It plays the Zoomies on this page only. An FM-1 is the business of "Keep and share", further down, and of nothing here.
import { perform } from "./easy-perform.js";

const $ = (id) => document.getElementById(id);
// the keys of a keyboard that the panel itself takes for the sixteen white keys (site/js/emu-port.js says so on the page)
const CODES = ["KeyQ", "KeyW", "KeyE", "KeyR", "KeyT", "KeyY", "KeyU", "KeyI", "KeyA", "KeyS", "KeyD", "KeyF", "KeyG", "KeyH", "KeyJ", "KeyK"];
const NOTES = new Set(["yarn", "groove"]);             // what the white keys are when they sound: notes of your own, or (YOUR GROOVE) taps of a rhythm, which sound too
const THERE = { groove: "be taps of a rhythm", box: "open and pack boxes", tempo: "tap the tempo", bend: "bend the sound", band: "ask the band for room or a finish", ask: "be explained" };

const el = (tag, props = {}, ...kids) => { const e = Object.assign(document.createElement(tag), props); e.append(...kids); return e; };
const txt = (e, s) => { if (e.textContent !== s) e.textContent = s; };
const attr = (e, k, v) => { if (e.getAttribute(k) !== v) e.setAttribute(k, v); };
const hid = (e, yes) => { if (e.hidden !== yes) e.hidden = yes; };
const off = (e, yes) => attr(e, "aria-disabled", yes ? "true" : "false");          // (not `disabled`: a button that is off for a moment keeps the keyboard's place)
const isOff = (e) => e.getAttribute("aria-disabled") === "true";
const many = (n, one, more) => `${n} ${n === 1 ? one : more}`;
const calmly = (s) => { const t = s.toLowerCase(); return t.charAt(0).toUpperCase() + t.slice(1); };      // (a screen reader spells out capitals)

/** bridge: the page's one Bridge. -> { view } ; the view is "panel" until somebody asks for the other, here or in the address (?view=easy) */
export function views(bridge) {
  let view = "panel", unwatch = null, raf = 0, drawn = null, drawnAt = 0, warned = null, later = 0;
  const calm = matchMedia("(prefers-reduced-motion: reduce)"), ctx = $("easy-screen").getContext("2d");
  const now = () => bridge.now, about = () => bridge.about;

  // ------------------------------------------------------------------------------------------------ pressing and holding ---
  // One way in for a finger, a mouse and a key: each is a hold of its own, so two fingers are two, and a finger that slides off, a call that comes in, a tab that
  // goes away or a section that closes lets go. what(): the instrument's keys and buttons to hold, or null: not now. least: ms it lasts at least. click: for a press
  // that comes with neither a pointer nor a key (a screen reader's), how long it is held. (Either may be a function: some are only known once it is on)
  const holds = new Set();
  function holdable(e, name, what, { least = 50, click = 0 } = {}) {
    const mine = new Set();
    const down = (by) => {
      const w = isOff(e) ? null : what();
      if (w && bridge.hold(`${name}:${by}`, w)) { mine.add(by); holds.add(`${name}:${by}`); }
    };
    const ms = (v) => (typeof v === "function" ? v() : v);
    const up = (by) => { if (mine.delete(by)) { holds.delete(`${name}:${by}`); bridge.release(`${name}:${by}`, ms(least)); e.at = performance.now(); } };
    e.addEventListener("pointerdown", (ev) => {
      if (ev.button) return;
      e.at = performance.now();
      try { e.setPointerCapture(ev.pointerId); } catch { /* a pointer that has gone already */ }
      down(`p${ev.pointerId}`);
    });
    for (const t of ["pointerup", "pointercancel", "lostpointercapture"]) e.addEventListener(t, (ev) => up(`p${ev.pointerId}`));
    e.addEventListener("keydown", (ev) => {
      if ((ev.key !== " " && ev.key !== "Enter") || ev.ctrlKey || ev.metaKey || ev.altKey) return;
      ev.preventDefault();
      e.at = performance.now();
      if (!ev.repeat) down(`k${ev.key}`);
    });
    e.addEventListener("keyup", (ev) => up(`k${ev.key}`));
    e.addEventListener("blur", () => { for (const by of [...mine]) if (by[0] === "k") up(by); });
    e.addEventListener("contextmenu", (ev) => ev.preventDefault());
    e.addEventListener("click", () => {
      if (!ms(click) || performance.now() - (e.at ?? -1e9) < 1500 || mine.size) return;
      down("c");
      setTimeout(() => up("c"), ms(click));
    });
    bridge.addEventListener("letgo", () => mine.clear());
  }
  const press = (e, f) => e.addEventListener("click", () => { if (!isOff(e) && bridge.ready) f(); });
  const key = (name) => ({ btn: 1 << about().btn[name] });
  const until = (ok, ms) => new Promise((res) => {
    const t0 = performance.now();
    const done = (v) => { bridge.removeEventListener("change", look); clearInterval(tick); res(v); };
    const look = () => { if (ok()) done(true); else if (performance.now() - t0 > ms) done(false); };
    const tick = setInterval(look, 50);
    bridge.addEventListener("change", look);
    look();
  });

  // ------------------------------------------------------------------------------------------------ what is on the page ---
  const knobs = [0, 1, 2, 3].map((i) => {
    const name = el("label", { htmlFor: `easy-k${i}` }), value = el("output", { htmlFor: `easy-k${i}` }), what = el("p", { id: `easy-k${i}-what`, className: "term" });
    const range = el("input", { type: "range", id: `easy-k${i}`, min: 0, max: 100, step: 2 });
    range.setAttribute("aria-describedby", what.id);
    $("easy-knobs").append(el("div", { className: "knob" }, name, value, range, what));
    const k = { name, value, what, range, want: null, until: 0 };
    // the instrument's knobs turn by clicks, two to a click: the slider asks for as many as lie between where the knob is and where the thumb went. What it showed
    // meanwhile is only where it asked to be; a moment after the last move it shows what the instrument says again
    range.addEventListener("input", () => {
      if (!bridge.ready || !now().macros) return;
      const base = k.want ?? now().knobs[i].v, n = Math.round((+range.value - base) / 2);
      if (n) { bridge.turn(about().enc.k1 + i, n); k.want = Math.max(0, Math.min(100, base + n * 2)); }
      k.until = performance.now() + 450;
      clearTimeout(later);
      later = setTimeout(render, 500);
    });
    return k;
  });
  const keys = Array.from({ length: 16 }, (_, i) => {
    const b = el("button", { type: "button", className: "key", textContent: String(i + 1) });
    b.setAttribute("aria-label", `Note ${i + 1}${i === 0 ? ", the lowest" : i === 15 ? ", the highest" : ""}`);
    b.setAttribute("aria-pressed", "false");
    holdable(b, `key${i}`, () => (bridge.ready && NOTES.has(now().white) ? { keys: 1 << about().white[i] } : null), { click: 90 });
    $("easy-keys").append(b);
    return b;
  });
  // the same letters as the panel's own, while one of these keys has the keyboard
  const typed = new Map();
  $("easy-keys").addEventListener("keydown", (ev) => {
    const i = CODES.indexOf(ev.code);
    if (i < 0 || ev.ctrlKey || ev.metaKey || ev.altKey) return;
    ev.preventDefault();
    if (ev.repeat || typed.has(ev.code) || !bridge.ready || !NOTES.has(now().white)) return;
    if (bridge.hold(`typed:${ev.code}`, { keys: 1 << about().white[i] })) typed.set(ev.code, i);
  });
  const untype = (code) => { if (typed.delete(code)) bridge.release(`typed:${code}`); };
  addEventListener("keyup", (ev) => untype(ev.code));
  $("easy-keys").addEventListener("focusout", (ev) => { if (!$("easy-keys").contains(ev.relatedTarget)) for (const c of [...typed.keys()]) untype(c); });
  bridge.addEventListener("letgo", () => typed.clear());

  press($("easy-play"), () => bridge.tap(key("play")));
  $("easy-mute").addEventListener("click", () => bridge.toggleMute());
  $("easy-resume").addEventListener("click", () => bridge.resume());
  press($("easy-prev"), () => bridge.turn(about().enc.preset, -1));
  press($("easy-next"), () => bridge.turn(about().enc.preset, 1));
  press($("easy-catch"), () => bridge.tap(key("seq")));
  press($("easy-back"), () => bridge.tap(key(now().white === "ask" ? "glo" : "home")));
  // HOME, held: the instrument says what it will do, fills a line, and does it; let go before that and nothing changes. A press too short to be a hold would be
  // HOME's tap, which goes to another page: so a press here is never shorter than the instrument takes for "never mind"
  // (a screen reader's press is one whole hold, which does the one thing it said)
  const undo = $("easy-undo"), undoHold = { least: 320, click: 800 };
  holdable(undo, "undo", () => (bridge.ready && now().white !== "ask" ? key("home") : null), { least: () => undoHold.least, click: () => undoHold.click });
  $("easy-on").addEventListener("click", () => {
    if (bridge.phase === "on") bridge.resume(); else bridge.switchOn();
  });
  // shaping a performance: a part of its own (easy-perform.js), with the same ways of pressing and the same eyes
  const stage = perform(bridge, { $, el, txt, attr, hid, off, many, holdable, press, key, until, letGo, redraw: () => render() });

  function letGo() {                                     // of everything this view holds
    for (const id of [...holds]) bridge.release(id, 0);
    holds.clear();
    stage.letGo();
    for (const c of [...typed.keys()]) untype(c);
  }

  // ------------------------------------------------------------------------------------------------ saying how it is ---
  const goes = (t) => String(t).replace(/^back to\b/, "goes back to");        // (the screen says "back to before …"; a sentence needs its verb)
  function render() {
    if (view !== "easy") return;
    const s = now(), a = about(), ready = bridge.ready, sound = bridge.audio === "running";
    // (the page was hidden and shown again: the instrument answers within a moment, and swapping the view meanwhile would lose the player's place and focus)
    if (!ready && bridge.phase === "on" && sound && !$("easy-live").hidden) return;
    const woke = ready && $("easy-live").hidden && [document.body, $("easy-on")].includes(document.activeElement);
    hid($("easy-off"), ready);
    hid($("easy-live"), !ready);
    if (woke) $("easy-play").focus({ preventScroll: true });      // (Switch on has just hidden itself: the keyboard goes on from Play, not from the top of the page)
    if (!ready) {
      const p = bridge.phase, on = $("easy-on");
      txt($("easy-why"), p === "starting" ? "Starting. This takes a moment the first time."
        : p === "failed" ? `${bridge.trouble} Nothing is playing.`
        : p === "unable" ? "This Zoomies can't be played from the big controls. The FM-1's panel plays it, and nothing is lost by switching."
        : p === "on" ? (sound ? "Waking them up." : "The browser is holding the sound back, so nothing is playing yet.")
        : "Switch it on and the pets start playing. Sound starts when you do.");
      txt(on, p === "starting" ? "Starting…" : p === "on" ? "Let it sound" : "Switch on");
      on.disabled = p === "starting" || p === "unable" || (p === "on" && sound) || !bridge.startable;
      hid(on, p === "unable" || (p === "on" && sound));
      hid($("easy-to-panel"), p !== "unable");
      return;
    }
    if (undoHold.tap !== a.tap) { undoHold.tap = a.tap; undoHold.least = a.tap + 70; undoHold.click = a.hold + 250; }

    // the top: is it sounding, is it playing, where, and what it just said
    const stopped = !sound, ending = s.end > 0;
    $("easy-state").className = stopped ? "is-stopped" : s.on ? "is-on" : "is-off";
    txt($("easy-state-text"), stopped ? "The browser has paused the sound. Nothing is playing."
      : [s.on ? `Playing in ${s.vibe}` : `Napping in ${s.vibe}. Nobody plays until you press Play or a note`, s.on && s.caught ? ", caught" : "",
        s.on && s.space === 1 ? `. Room ${s.depth} is on` : s.on && s.space === 2 ? ". Everybody is coming back" : "",
        s.on && s.end === 1 ? ". Finishing on the bar line" : s.on && s.end === 2 ? ". The last notes" : "", s.led ? ". Following a clock from outside" : "",
        bridge.muted ? ". Muted on this page" : "", "."].join(""));
    txt($("easy-play"), !s.on ? "Play" : ending ? "Stop now" : "Pause");
    attr($("easy-mute"), "aria-pressed", String(bridge.muted));
    [...$("easy-beat").children].forEach((d, i) => d.classList.toggle("now", !stopped && s.beat === i + 1));
    txt($("easy-said"), s.say.live ? `${s.say.a}${s.say.b ? `: ${s.say.b}` : ""}` : "");
    hid($("easy-audio"), !stopped);
    txt($("easy-audio-text"), bridge.audio === "closed" ? "The sound has stopped for good. Switch off, and on again." : "The browser is holding the sound back.");
    hid($("easy-resume"), bridge.audio === "closed");

    // somewhere else: a page of the panel's is open, and the knobs and keys mean something else there
    const ask = s.white === "ask", away = ask || (!s.room && s.paws !== 1 && !stage.going);
    hid($("easy-away"), !away);
    if (away) {
      txt($("easy-away-text"), ask ? "The instrument is answering questions (ASK A CAT, opened on the FM-1's panel). Anything pressed now is explained and not played."
        : `The instrument is on its ${s.pname || "other"} page, opened on the FM-1's panel.${s.macros ? "" : ` The four sliders would turn ${s.knobs.map((k) => k.n).filter(Boolean).join(", ")} there, so they rest.`}`
          + `${NOTES.has(s.white) ? "" : ` The note keys would ${THERE[s.white] || "do something else"} there, so they rest too.`}`);
      txt($("easy-back"), ask ? "Carry on playing" : "Back to the room");
    }

    // a feeling: the place, and the one on either side of it
    txt($("easy-vibe-name"), s.vibe);
    txt($("easy-prev-name"), s.prev);
    txt($("easy-next-name"), s.next);
    off($("easy-prev"), ask);
    off($("easy-next"), ask);
    if (s.warn) warned = { vibe: s.vibe, until: performance.now() + 9000 };
    else if (warned && (warned.vibe !== s.vibe || performance.now() > warned.until)) warned = null;
    txt($("easy-warn"), s.warn ? `You've changed the sound in ${s.vibe}, and leaving drops those changes. Press again now to go. Afterwards, Hold to take back brings this place back as it was.`
      : warned ? `Still in ${s.vibe}, with your changes. To leave, press twice within a couple of seconds.` : "");

    // the sound: the four knobs as the instrument has them
    const t = performance.now();
    knobs.forEach((k, i) => {
      const is = s.knobs[i];
      txt(k.name, is.n || "-");
      txt(k.value, String(is.v));
      txt(k.what, is.w);
      if (k.range.disabled !== !s.macros) k.range.disabled = !s.macros;
      if (t > k.until) { k.want = null; if (+k.range.value !== is.v) k.range.value = is.v; }
      attr(k.range, "aria-valuetext", `${is.v} of 100`);
    });

    // notes of your own: what is down, whoever pressed it; what is sounding; and how many of yours go round
    keys.forEach((b, i) => {
      const bit = 1 << a.white[i];
      off(b, !NOTES.has(s.white));
      attr(b, "aria-pressed", String(!!(s.keys & bit) && NOTES.has(s.white)));
      b.classList.toggle("lit", !!(s.lit & bit) && NOTES.has(s.white));
    });
    txt($("easy-yours"), [s.kept ? `${many(s.kept, "note of yours is", "notes of yours are")} in the ${s.caught ? "caught tune" : "tune"}, and ${s.kept === 1 ? "stays" : "stay"}.` : "",
      s.air ? `${many(s.air, "note of yours is", "notes of yours are")} going round, fading a little each time.` : ""].filter(Boolean).join(" "));

    // holding it still, and taking something back
    attr($("easy-catch"), "aria-pressed", String(!!s.caught));
    txt($("easy-catch"), s.caught ? "Caught. Let it wander again" : "Catch this bit");
    off($("easy-catch"), ask);
    txt($("easy-catch-how"), s.caught ? "Everybody's pattern is held as it was and goes round. You can still shape the sound, and a note you add now stays in the tune."
      : "Like what you hear? Catching holds everybody's pattern as it is, so it keeps going round.");
    off(undo, ask);
    const h = s.hold, holding = h.what === "home" || h.what === "slate";
    $("easy-undo-bar").firstElementChild.style.width = `${holding ? h.pct : 0}%`;
    $("easy-undo-bar").classList.toggle("slate", h.what === "slate");
    txt($("easy-undo-how"), h.what === "slate" ? "Let go now to stop here. Keep holding, and everything starts afresh: a clean slate. That can be taken back too."
      : h.what === "home" ? (h.pct ? `${calmly(h.big)}: it ${goes(h.small)}. Let go now and nothing changes.` : "Keep holding.")
      : s.step ? `Held now, it ${goes(s.undo)}.` : "There's nothing to take back right now. Held on past that, everything starts afresh (a clean slate), and that can be taken back too.");

    stage.render(s, a);
  }
  bridge.addEventListener("change", render);
  // what the instrument says at the foot of its screen is read out once, as it says it; nothing else on this view speaks by itself
  bridge.addEventListener("said", () => {
    const say = now()?.say;
    if (view === "easy" && say && say.live && say.a) txt($("easy-live-say"), `${calmly(say.a)}${say.b ? `. ${calmly(say.b)}` : ""}`);
  });

  // ------------------------------------------------------------------------------------------------ the pets ---
  // The instrument's own screen, drawn again here as it changes: the pets are the instrument's, not a second drawing of them. Only while this view is on the page
  // and the page can be seen; and a couple of times a second where less motion was asked for
  function mirror(t) {
    raf = requestAnimationFrame(mirror);
    const d = bridge.drawn, from = bridge.screen;
    if (!d || d === drawn || !from || !from.width || (calm.matches && t - drawnAt < 500)) return;
    drawn = d;
    drawnAt = t;
    ctx.imageSmoothingEnabled = false;
    ctx.drawImage(from, 0, 0, 240, 240);
  }

  // ------------------------------------------------------------------------------------------------ one view or the other ---
  function show(to, say = true) {
    if (to === view) return;
    letGo();
    bridge.releaseAll();                                 // (whatever either view held: a key let go of in the other one would never come up)
    view = to;
    const is = to === "easy";
    $("bench").dataset.view = to;
    hid($("easy"), !is);
    attr($("view-panel"), "aria-pressed", String(!is));
    attr($("view-easy"), "aria-pressed", String(is));
    if (is) { unwatch = bridge.watch(); raf = requestAnimationFrame(mirror); render(); }
    else { if (unwatch) unwatch(); unwatch = null; cancelAnimationFrame(raf); drawn = null; }
    if (say) {                                           // the address says which, so a link opens the same one; nothing is kept in the browser
      const u = new URL(location.href);
      if (is) u.searchParams.set("view", "easy"); else u.searchParams.delete("view");
      history.replaceState(history.state, "", u.pathname + u.search + u.hash);
    }
  }
  $("view-panel").addEventListener("click", () => show("panel"));
  $("view-easy").addEventListener("click", () => show("easy"));
  for (const id of ["easy-to-panel", "easy-to-panel-2"]) $(id).addEventListener("click", () => { show("panel"); $("view-panel").focus(); });
  $("views").hidden = false;
  if (new URLSearchParams(location.search).get("view") === "easy") show("easy", false);
  return { get view() { return view; }, show };
}
