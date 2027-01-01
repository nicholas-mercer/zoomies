// SPDX-License-Identifier: GPL-3.0-only
// "Shape a performance", on the Play page's big controls (site/js/easy.js): PAWS ON as the instrument has it, and nothing added to it. Four faces, which are the
// instrument's own and are shown as it says it has them: four things to hold that bend the sound freely; four in time with the music; THE BAND, where a tap
// asks for room or a finish; and YOUR GROOVE, where every white key is a tap of a rhythm and whoever has the tune plays it back (docs/borrow-my-groove/CONTRACT.md). Which face it is, what each is called, how far each is held, who waits for the room and how many beats are left to the bar line all
// come from the instrument (bridge.now). A hand on the panel, or a controller, changes what is shown here like any press here does.
//
// How it is pressed (app/app.c, paws and input): black key 11 is PAWS ON for as long as it is held, and a white key with it bends the sound, or on THE BAND is a tap.
// So every press here is those two keys together, and lets go of both: nothing is left on that wasn't asked to stay. The room is what the instrument keeps.
// YOUR GROOVE is on for as long as its face is up, so there black key 11 stays held by this page until Leave, another face, or this part being shut: then it is off.
// a few words for each, by the name the instrument gives it (docs/MANUAL.md). A name that isn't here gets none
const BENDS = { WOBBLE: "sways in and out of the dark", SHINE: "opens up, bright", BLOOM: "echoes, and a bigger room", PUMP: "ducks on each beat and springs back",
  PULSE: "opens on every beat and shuts between them", SWELL: "opens until the next bar begins, with more and more echo", CHOP: "cuts the tune to pieces, in time",
  SNAG: "catches what was just played and sends it round" };
const FACES = ["Freely", "In time with the music", "The band: room, and a finish", "Your rhythm: tap, and the tune answers"];
const GROOVE = 3, TAP = 5;                               // (the fourth face; and the white key the pad taps: which one makes no difference to a rhythm)
const FAR = ["a little", "more", "a lot", "all the way"];

/** ui: what easy.js presses and draws with. -> { render(now, about), letGo(), going } */
export function perform(bridge, { $, el, txt, attr, hid, off, many, holdable, press, key, until, letGo, redraw }) {
  const now = () => bridge.now, about = () => bridge.about;
  const faces = [], bends = [], rooms = [];
  let going = false;
  function build() {                                     // once it says how many faces PAWS ON has
    if (faces.length || !about()) return;
    for (let f = 0; f < Math.min(about().faces, FACES.length); f++) {
      const b = el("button", { type: "button", textContent: FACES[f] });
      b.setAttribute("aria-pressed", "false");
      press(b, () => toFace(f));
      $("easy-faces").append(b);
      faces.push(b);
    }
    for (let w = 0; w < 4; w++) {
      const name = el("strong", { id: `easy-bend${w}` }), how = el("span", { className: "term" }), row = el("div", { className: "levels" });
      const levels = FAR.map((far, n) => {
        const b = el("button", { type: "button", className: "hold", textContent: String(n + 1) });
        b.setAttribute("aria-pressed", "false");
        holdable(b, `bend${w}${n}`, () => (bridge.ready && now().face < 2 && now().white !== "ask" && !going ? { keys: 1 << about().black[10] | 1 << about().white[w * 4 + n] } : null), { click: 1500 });
        row.append(b);
        return { b, far };
      });
      const box = el("div", { className: "lean", role: "group" }, el("p", {}, name, " ", how), row);
      box.setAttribute("aria-labelledby", name.id);
      $("easy-bend").append(box);
      bends.push({ box, name, how, levels });
    }
    for (let n = 1; n <= 4; n++) {
      const b = el("button", { type: "button", textContent: `Room ${n}` });
      b.setAttribute("aria-pressed", "false");
      press(b, () => band(n - 1));
      $("easy-room-keys").append(b, " ");
      rooms.push(b);
    }
  }
  // PAWS ON's faces go round on FX, while it is open. It is opened as a hand would: black key 11 held, FX tapped until the instrument says it is the one, and let go
  const stay = () => bridge.hold("groove", { keys: 1 << about().black[10] });      // YOUR GROOVE's face, up until it is let go of
  async function toFace(goal) {
    if (going || !bridge.ready) return;
    if (goal !== GROOVE) bridge.release("groove", 0);     // (another face: that is leaving it)
    if (now().face === goal) { if (goal === GROOVE) { stay(); redraw(); } return; }
    going = true;
    redraw();
    try {
      bridge.hold("face", { keys: 1 << about().black[10] });
      if (!await until(() => !!now() && now().paws > 0, 800)) return;
      for (let i = 0; i < about().faces && now() && now().face !== goal; i++) {
        const was = now().face;
        if (!now().paws || !bridge.holding("face")) return;     // (let go of meanwhile: FX anywhere else is another page)
        bridge.tap(key("fx"));
        if (!await until(() => !!now() && now().face !== was, 800)) return;
      }
    } finally {
      if (goal === GROOVE && now() && now().face === GROOVE && bridge.holding("face")) stay();
      bridge.release("face");
      going = false;
      redraw();
    }
  }
  // THE BAND's keys are taps: the white key, with black key 11 for the moment it takes
  const band = (white) => { if (now().face === 2 && now().on && !going) bridge.tap({ keys: 1 << about().black[10] | 1 << about().white[white] }, 90); };
  press($("easy-room-back"), () => { if (now().space === 1) band(now().depth - 1); });
  press($("easy-finish"), () => { if (now().end === 0) band(12); });
  press($("easy-never"), () => { if (now().end === 1) band(12); });
  press($("easy-stop"), () => { if (now().on) bridge.tap(key("play")); });
  // YOUR GROOVE: the pad is one white key, held for as long as the finger is down (a tap is when it goes down); Leave lets go of the face
  holdable($("easy-tap"), "tap", () => (bridge.ready && now().white === "groove" && !going ? { keys: 1 << about().white[TAP] } : null), { click: 90 });
  press($("easy-groove-leave"), () => { bridge.release("groove", 0); redraw(); });
  // closed, it holds nothing: what was being bent glides home. The room stays, as it does on the instrument: it was asked to
  $("easy-perform").addEventListener("toggle", () => { if (!$("easy-perform").open) letGo(); redraw(); });
  bridge.addEventListener("letgo", () => redraw());     // (the page was left, or the instrument went: the face is not held any more, and it says so)

  function render(s) {
    build();
    const ask = s.white === "ask";
    const tapping = s.white === "groove", g = s.groove;
    faces.forEach((b, f) => { attr(b, "aria-pressed", String(s.face === f && (f !== GROOVE || tapping))); off(b, going || ask); });
    hid($("easy-bend"), s.face >= 2);
    hid($("easy-band"), s.face !== 2);
    hid($("easy-groove"), s.face !== GROOVE || !g);
    if (s.face === GROOVE && g) {
      txt($("easy-groove-state"), going ? "Changing…" : !tapping ? "It's off, and the keys are notes. Press “Your rhythm” to tap one."
        : !s.on ? "They're napping. A tap wakes them, and is your first."
        : !g.state ? "Getting ready…"
        : !g.can ? `${g.who} has the tune and isn't playing just now, so nobody answers. Wake ${g.who}, or bring the band back.`
        : g.state === 2 ? `${g.who} is playing your rhythm. ${many(g.left, "bar", "bars")} left, then the tune is its own again. Tap, and it's your turn.`
        : "Your turn. Tap three times or more, then stop for a moment: the answer begins when the next bar does.");
      off($("easy-tap"), !tapping || going || ask);
      off($("easy-groove-leave"), !tapping || going);
    }
    txt($("easy-face-how"), going ? "Changing…" : s.face === 1 && !s.on ? "Nothing is playing, so there's no beat for these to follow. Press Play first."
      : s.face < 2 ? "Hold one, or several. Further right goes further. Let go, and the sound glides back to where your sliders are." : "");
    bends.forEach((r, w) => {
      const is = s.lean[w];
      hid(r.box, !is.n || s.face >= 2);
      txt(r.name, is.n);
      txt(r.how, BENDS[is.n] || "");
      r.levels.forEach(({ b, far }, n) => {
        attr(b, "aria-label", `${is.n}, ${far}`);
        attr(b, "aria-pressed", String(s.white === "bend" && is.at === n + 1));
        off(b, ask || going);
      });
    });
    if (s.face !== 2) return;
    const beats = s.lands ? ` in ${many(s.lands, "beat", "beats")}` : "";
    txt($("easy-band-state"), !s.on ? (s.say.a === "THE END" ? "It ended. Play goes on from that bar line, with the same tune." : "They're napping. Press Play first.")
      : s.end === 2 ? "The last notes. Stop now ends them at once."
      : s.end === 1 ? `Finishing on the bar line${beats}. Never mind calls it off.`
      : s.space === 1 ? `Room ${s.depth} is on: ${s.waits.length ? `${s.waits.join(" and ")} ${s.waits.length === 1 ? "waits" : "wait"}` : "it's quieter, and nobody can wait"}. The tune plays on.`
      : s.space === 2 ? `Everybody is coming back on the bar line${beats}.` : "Everybody plays.");
    rooms.forEach((b, n) => { attr(b, "aria-pressed", String(s.space === 1 && s.depth === n + 1)); off(b, !s.on || s.end === 2); });
    off($("easy-room-back"), !s.on || s.space !== 1);
    attr($("easy-finish"), "aria-pressed", String(s.end > 0));
    off($("easy-finish"), !s.on || s.end !== 0);
    off($("easy-never"), s.end !== 1);
    off($("easy-stop"), !s.on);
  }
  return { render, letGo: () => { bridge.release("face", 0); bridge.release("groove", 0); }, get going() { return going; } };
}
