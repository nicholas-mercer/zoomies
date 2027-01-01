// SPDX-License-Identifier: GPL-3.0-only
// The app's own part of the instrument's worklet (base/web/emu/worklet.js: loaded first). Two things, both for the website's other view of the same instrument
// (site/js/bridge.js, docs/browser-instrument/CONTRACT.md), and neither does anything until a page asks:
//
//   hands  { type: "app", keys, btn }: what that view holds down. The panel sends the instrument ALL its keys each time one changes, so a second sender would be
//          let go of by the first; here the two are put together, and the instrument gets one set of keys and one of buttons, as it always did. What is written
//          down for "Copy session" is that one set.
//   eyes   { type: "app", watch }: while it is on, what the instrument says of itself (app/web.c zoomies_now) is read about 15 times a second of the sound's own
//          time and sent only when it differs: { type: "app", now }. First, once, what never changes: { type: "app", about }.
const view = { keys: 0, btn: 0 }, panel = { keys: 0, btn: 0 };
const register = globalThis.registerProcessor;
globalThis.registerProcessor = (name, Proc) => register(name, name !== "fm1" ? Proc : class extends Proc {
  onMessage(m) {
    if (m && m.type === "keys") { panel.keys = m.mask >>> 0; m = { ...m, mask: (panel.keys | view.keys) >>> 0 }; }
    else if (m && m.type === "buttons") { panel.btn = m.mask >>> 0; m = { ...m, mask: (panel.btn | view.btn) >>> 0 }; }
    return super.onMessage(m);
  }
});

let watch = false, last = "", due = 0;
function text(fm1, at) {                                 // (ASCII, and a worklet has no TextDecoder everywhere)
  const m = new Uint8Array(fm1.mem.buffer, at, 2048);
  let s = "";
  for (let i = 0; i < m.length && m[i]; i++) s += String.fromCharCode(m[i]);
  return s;
}
globalThis.fm1App = {
  message(fm1, m) {
    const ex = fm1.ex;
    if (m.keys !== undefined && (m.keys >>> 0) !== view.keys) {
      view.keys = m.keys >>> 0;
      fm1.rec("k", (panel.keys | view.keys) >>> 0);
      ex.web_keys((panel.keys | view.keys) >>> 0);
    }
    if (m.btn !== undefined && (m.btn >>> 0) !== view.btn) {
      view.btn = m.btn >>> 0;
      fm1.rec("b", (panel.btn | view.btn) >>> 0);
      ex.web_buttons((panel.btn | view.btn) >>> 0);
    }
    if (m.watch !== undefined) {
      watch = !!m.watch;
      last = "";
      due = 0;
      if (watch) fm1.port.postMessage({ type: "app", about: ex.zoomies_about ? text(fm1, ex.zoomies_about()) : "" });
    }
  },
  process(fm1) {
    if (!watch || !fm1.ex.zoomies_now || currentTime < due) return;
    due = currentTime + 1 / 15;
    const s = text(fm1, fm1.ex.zoomies_now());
    if (s === last) return;
    last = s;
    fm1.port.postMessage({ type: "app", now: s });
  },
};
