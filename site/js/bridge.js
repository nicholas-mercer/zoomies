// SPDX-License-Identifier: GPL-3.0-only
// One instrument, and one way for the page around it to play it and to know how it is (docs/browser-instrument/CONTRACT.md). The instrument is the one in the
// Play page's frame, and no other is ever made here. Whatever is pressed through this goes in where the panel's own keys and buttons go (app/web/emu/app_worklet.js
// puts the two together), and what this says of the instrument is what the instrument said of itself a moment ago (app/web.c, zoomies_now): nothing here remembers
// "caught", "playing" or "the room is on" by itself, so a press on the panel, a controller or a clock can't leave it wrong.
//
//   change   something it says of itself is different, or the sound's state is
//   said     the instrument said something new at the foot of its screen: bridge.now.say
const LEAST = 50;                                        // ms a press lasts at least: the instrument reads its keys every 16 ms (as the panel's own keyboard presses do)

export class Bridge extends EventTarget {
  about = null;                                          // what never changes while it is on: which bit is which key, button and knob
  now = null;                                            // what it last said of itself, or null: nothing is known, and nothing may be assumed
  phase = "off";                                         // off, starting, on, failed (why: this.trouble), unable (it is on, and can't be played from here)
  trouble = "";
  audio = "off";                                         // the browser's own word for the sound: off, running, suspended, interrupted, closed
  muted = false;
  #port = null; #ac = null; #frame = null; #holds = new Map(); #keys = 0; #btn = 0; #watching = false; #said = 0; #seen = []; #n = 0;

  constructor() {
    super();
    // a key that is held can't be let go of where the release won't be seen: another window, another tab, the panel's own frame
    addEventListener("blur", () => this.releaseAll());
    document.addEventListener("visibilitychange", () => { if (document.hidden) this.releaseAll(); this.#watch(); });
    addEventListener("pagehide", () => this.releaseAll());
    addEventListener("zoomies-now", (e) => this.#heard(e.detail));
  }
  #changed() { this.dispatchEvent(new Event("change")); }

  /** the frame was put on the page, or loaded again: its own Switch on, Mute and what it says of starting are watched, never copied */
  frame(f) {
    for (const o of this.#seen) o.disconnect();
    this.#seen = [];
    this.#frame = f;
    const doc = f.contentDocument, go = doc && doc.getElementById("go"), mute = doc && doc.getElementById("mute"), alert = doc && doc.getElementById("alert");
    if (!go || !mute || !alert) { this.phase = "off"; this.#changed(); return; }
    const look = () => {
      this.muted = mute.getAttribute("aria-pressed") === "true";
      if (this.phase === "on" || this.phase === "unable") { this.#changed(); return; }
      this.trouble = alert.textContent.trim();
      this.phase = go.disabled ? "starting" : this.trouble ? "failed" : "off";
      this.#changed();
    };
    for (const [el, what] of [[go, { attributes: true, attributeFilter: ["disabled"] }], [mute, { attributes: true, attributeFilter: ["aria-pressed"] }], [alert, { childList: true, characterData: true, subtree: true }]]) {
      const o = new MutationObserver(look);
      o.observe(el, what);
      this.#seen.push(o);
    }
    look();
  }
  /** Switch on, which is the instrument's own button: a browser lets sound begin only from a press, and this is called from one */
  switchOn() {
    const go = this.#frame?.contentDocument?.getElementById("go");
    if (go && !go.disabled && this.phase !== "on") go.click();
    return !!go;
  }
  get startable() { return !!this.#frame?.contentDocument?.getElementById("go"); }
  /** it is on: what its frame handed over (site/js/emu-port.js). sound: { node, ac }, or null where the instrument is an older one */
  on(sound) {
    this.#port = sound && sound.node ? sound.node.port : null;
    this.#ac = sound ? sound.ac : null;
    this.about = this.now = null;
    this.#holds.clear();
    this.#keys = this.#btn = 0;
    this.phase = this.#port ? "on" : "unable";
    this.trouble = "";
    if (this.#ac) {
      const ac = this.#ac;
      ac.addEventListener("statechange", () => { if (this.#ac === ac) { this.audio = ac.state; this.#changed(); } });
      this.audio = ac.state;
    }
    this.#watching = false;
    this.#watch();
    this.#changed();
  }
  /** it was switched off, or its frame went */
  off() {
    this.#port = this.#ac = null;
    this.about = this.now = null;
    this.#holds.clear();
    this.#keys = this.#btn = 0;
    this.#watching = false;
    this.phase = this.audio = "off";
    this.#changed();
  }
  get ready() { return this.phase === "on" && !!this.about && !!this.now; }
  /** the browser stopped the sound (another app took it, or it never let it begin): asked to go on, from a press */
  async resume() {
    if (!this.#ac || this.#ac.state === "running" || this.#ac.state === "closed") return;
    try { await this.#ac.resume(); } catch { /* it says so by staying as it is */ }
  }
  toggleMute() { this.#frame?.contentDocument?.getElementById("mute")?.click(); }
  /** the instrument's own screen, to be drawn again somewhere else, and a number that is another whenever it has drawn */
  get screen() { return this.#frame?.contentDocument?.getElementById("screen") || null; }
  get drawn() { return this.#frame?.contentWindow?.emuLast || null; }

  // ---- how it is: asked for only while somebody is looking, and only as often as the instrument's side gives it (about 15 times a second, and only when it differs)
  #wanted = 0;
  /** somebody wants to know how it is (a view on the page). -> call it to say they no longer do */
  watch() {
    this.#wanted++;
    this.#watch();
    let done = false;
    return () => { if (!done) { done = true; this.#wanted--; this.#watch(); } };
  }
  #watch() {
    const on = this.#wanted > 0 && !document.hidden && !!this.#port;
    if (on === this.#watching) return;
    this.#watching = on;
    try { this.#port?.postMessage({ type: "app", watch: on }); } catch { /* it has gone */ }
    if (!on && this.now) { this.now = null; this.#changed(); }         // (nobody is asking: what was known is not known any more)
  }
  #heard(m) {
    if (!this.#port || !m) return;
    if (m.about !== undefined) {
      try { this.about = m.about ? JSON.parse(m.about) : null; } catch { this.about = null; }
      if (!this.about) { this.phase = "unable"; this.#changed(); }
    }
    if (m.now === undefined || !this.#watching) return;
    let now;
    try { now = JSON.parse(m.now); } catch { return; }
    this.now = now;
    this.#changed();
    if (now.say && now.say.id !== this.#said) {
      const first = !this.#said;
      this.#said = now.say.id;
      if (!first) this.dispatchEvent(new Event("said"));
    }
  }

  // ---- playing it. A hold is one finger, one key of the keyboard or one tap, by a name of its own; what goes to the instrument is all of them together
  #sync() {
    let keys = 0, btn = 0;
    for (const h of this.#holds.values()) { keys |= h.keys; btn |= h.btn; }
    keys >>>= 0; btn >>>= 0;
    if (keys === this.#keys && btn === this.#btn) return;
    this.#keys = keys; this.#btn = btn;
    try { this.#port?.postMessage({ type: "app", keys, btn }); } catch { /* it has gone */ }
  }
  /** keys, btn: masks of the instrument's own bits (this.about says which is which) */
  hold(id, { keys = 0, btn = 0 }) {
    if (this.phase !== "on") return false;
    this.#holds.set(id, { keys: keys >>> 0, btn: btn >>> 0, at: performance.now() });
    this.#sync();
    return true;
  }
  holding(id) { return this.#holds.has(id); }
  /** least: it stays down at least this long from when it went down, however soon this is called */
  release(id, least = LEAST) {
    const h = this.#holds.get(id);
    if (!h) return;
    const go = () => { if (this.#holds.get(id) === h) { this.#holds.delete(id); this.#sync(); } };
    const wait = least - (performance.now() - h.at);
    if (wait > 0) setTimeout(go, wait); else go();
  }
  /** everything, now: the page can no longer see a release */
  releaseAll() {
    if (!this.#holds.size) return;
    this.#holds.clear();
    this.#sync();
    this.dispatchEvent(new Event("letgo"));
  }
  /** a short press, whatever the finger did: for buttons that mean something else when they stay down. One after another, with a moment up between them: two
   *  at once would be one press to the instrument, which counts a button going down and not how many asked */
  #taps = Promise.resolve();
  tap(what, ms = 80) {
    if (this.phase !== "on") return false;
    this.#taps = this.#taps.then(() => new Promise((next) => {
      const id = `tap${this.#n++}`;
      if (!this.hold(id, what)) { next(); return; }
      setTimeout(() => { this.release(id, 0); setTimeout(next, 40); }, ms);
    }));
    return true;
  }
  /** a knob, by as many clicks as the panel's own would give: role is one of this.about.enc */
  turn(role, n) {
    if (this.phase !== "on" || !n) return;
    try { this.#port?.postMessage({ type: "enc", role, n: n | 0 }); } catch { /* it has gone */ }
  }
}
