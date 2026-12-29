// SPDX-License-Identifier: GPL-3.0-only
// How heavy the website is and how soon it shows, in a throwaway, muted Chrome. A lab estimate on this computer, not what visitors get.
//   node tools/measure_site.mjs [app/build/site] [--url https://ifitfitsitsits.cc] [--runs 3] [--page /play/] [--json out.json]
//   node tools/measure_site.mjs app/build/site --serve 8490      only the server, to look around
// The folder is served as vercel.json says and Vercel documents it: a slash after folders, 404.html for what isn't there, ETags, Brotli.
// Needs Node 22 and Chrome (CHROME=/path/to/it). Nothing is installed, and Chrome's profile is deleted afterwards.
import { createServer } from "node:http";
import { createHash } from "node:crypto";
import { brotliCompressSync } from "node:zlib";
import { spawn } from "node:child_process";
import { mkdtempSync, readFileSync, rmSync, statSync, existsSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { extname, join, normalize, resolve } from "node:path";
import { fileURLToPath } from "node:url";

const ROOT = resolve(fileURLToPath(import.meta.url), "../..");
const TYPES = { ".html": "text/html; charset=utf-8", ".css": "text/css; charset=utf-8", ".js": "application/javascript; charset=utf-8", ".json": "application/json; charset=utf-8",
  ".svg": "image/svg+xml", ".png": "image/png", ".ico": "image/vnd.microsoft.icon", ".wasm": "application/wasm", ".woff2": "font/woff2", ".txt": "text/plain; charset=utf-8", ".xml": "application/xml" };
const PACK = new Set([".html", ".css", ".js", ".json", ".svg", ".wasm", ".txt", ".xml"]);

export function serve(dir, port = 0) {
  const conf = JSON.parse(readFileSync(join(ROOT, "vercel.json"), "utf8")), kept = new Map();
  const answer = (req, res) => {
    const u = new URL(req.url, "http://x"), path = decodeURIComponent(u.pathname), head = { "cache-control": "public, max-age=0, must-revalidate" };
    if (conf.trailingSlash && !path.endsWith("/") && !extname(path)) { res.writeHead(308, { location: `${path}/${u.search}` }).end(); return; }
    for (const h of conf.headers) {
      const right = (h.has || []).every((x) => x.type === "host" && new RegExp(`^${x.value}$`).test(req.headers.host));
      if (right && new RegExp(`^${h.source}$`).test(path)) for (const { key, value } of h.headers) head[key.toLowerCase()] = value;
    }
    let file = join(dir, normalize(path)), code = 200;
    if (path.endsWith("/")) file = join(file, "index.html");
    if (!file.startsWith(dir) || !existsSync(file) || !statSync(file).isFile()) { code = 404; file = join(dir, "404.html"); }
    if (!existsSync(file)) { res.writeHead(404, { "content-type": "text/plain" }).end("NOT_FOUND"); return; }
    const br = PACK.has(extname(file)) && /\bbr\b/.test(req.headers["accept-encoding"] || "");
    const key = `${file} ${br}`;
    if (!kept.has(key)) { const b = readFileSync(file); kept.set(key, { body: br ? brotliCompressSync(b) : b, etag: `"${createHash("md5").update(b).digest("hex")}"` }); }
    const { body, etag } = kept.get(key);
    head["content-type"] ||= TYPES[extname(file)] || "application/octet-stream";
    head.etag = etag;
    if (br) head["content-encoding"] = "br";
    if (code === 200 && req.headers["if-none-match"] === etag) { res.writeHead(304, head).end(); return; }
    head["content-length"] = body.length;
    res.writeHead(code, head).end(req.method === "HEAD" ? undefined : body);
  };
  return new Promise((ok) => { const s = createServer(answer).listen(port, "127.0.0.1", () => ok(s)); });
}

export async function chrome() {
  const profile = mkdtempSync(join(tmpdir(), "zoomies-chrome-"));
  const child = spawn(process.env.CHROME || "/Applications/Google Chrome.app/Contents/MacOS/Google Chrome",
    ["--headless=new", "--mute-audio", "--no-first-run", "--no-default-browser-check", "--remote-debugging-port=0", `--user-data-dir=${profile}`, "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
  const at = await new Promise((ok, no) => {
    let said = "";
    child.stderr.on("data", (d) => { const m = /ws:\/\/\S+/.exec(said += d); if (m) ok(m[0]); });
    child.on("exit", () => no(new Error(`Chrome stopped: ${said}`)));
  });
  const ws = new WebSocket(at);
  await new Promise((ok) => ws.addEventListener("open", ok));
  let id = 0;
  const waiting = new Map(), ears = new Set();
  ws.addEventListener("message", ({ data }) => {
    const m = JSON.parse(data);
    if (m.id) { const { ok, no } = waiting.get(m.id); waiting.delete(m.id); m.error ? no(new Error(m.error.message)) : ok(m.result); } else for (const f of ears) f(m);
  });
  const send = (method, params = {}, sessionId) => new Promise((ok, no) => { waiting.set(++id, { ok, no }); ws.send(JSON.stringify({ id, method, params, sessionId })); });
  return {
    /** a tab with storage of its own */
    async tab({ width = 1280, height = 800, phone = false } = {}) {
      const { browserContextId } = await send("Target.createBrowserContext");
      const { targetId } = await send("Target.createTarget", { url: "about:blank", browserContextId });
      const { sessionId } = await send("Target.attachToTarget", { targetId, flatten: true });
      const cdp = (m, p) => send(m, p, sessionId);
      for (const d of ["Page", "Network", "Runtime", "Log"]) await cdp(`${d}.enable`);
      await cdp("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: phone ? 2 : 1, mobile: phone });
      if (phone) await cdp("Emulation.setTouchEmulationEnabled", { enabled: true });
      return { cdp, on: (f) => { const g = (m) => m.sessionId === sessionId && f(m); ears.add(g); return () => ears.delete(g); },
        async run(expression) {
          const r = await cdp("Runtime.evaluate", { expression, awaitPromise: true, returnByValue: true, userGesture: true });
          if (r.exceptionDetails) throw new Error(r.exceptionDetails.exception?.description || r.exceptionDetails.text);
          return r.result.value;
        },
        close: () => send("Target.disposeBrowserContext", { browserContextId }) };
    },
    async close() { const gone = new Promise((ok) => child.on("exit", ok)); child.removeAllListeners("exit"); child.on("exit", () => 0); send("Browser.close").catch(() => 0);
      await Promise.race([new Promise((ok) => child.on("exit", ok)), new Promise((ok) => setTimeout(ok, 5000))]); void gone; ws.close();
      try { rmSync(profile, { recursive: true, force: true, maxRetries: 5, retryDelay: 200 }); } catch { /* Chrome was still tidying */ } },
  };
}
export const pause = (ms) => new Promise((ok) => setTimeout(ok, ms));

const WATCH = `window.__m = { lcp: 0, what: "", cls: 0, long: 0 };
new PerformanceObserver((l) => { for (const e of l.getEntries()) { __m.lcp = e.startTime; __m.what = (e.element ? e.element.tagName.toLowerCase() + "." + e.element.getAttribute("class") : "?"); } }).observe({ type: "largest-contentful-paint", buffered: true });
new PerformanceObserver((l) => { for (const e of l.getEntries()) if (!e.hadRecentInput) __m.cls += e.value; }).observe({ type: "layout-shift", buffered: true });
new PerformanceObserver((l) => { for (const e of l.getEntries()) __m.long += Math.max(0, e.duration - 50); }).observe({ type: "longtask", buffered: true });`;
const KINDS = { desktop: { width: 1280, height: 800, net: { latency: 40, down: 10e6 / 8, up: 5e6 / 8 }, cpu: 1 },
  phone: { width: 390, height: 844, phone: true, net: { latency: 150, down: 1.6e6 / 8, up: 750e3 / 8 }, cpu: 4 } };

async function visit(tab, url) {
  const got = new Map();
  let loaded;
  const load = new Promise((ok) => { loaded = ok; });
  const off = tab.on(({ method, params: p }) => {
    if (method === "Network.requestWillBeSent" && /^http/.test(p.request.url)) got.set(p.requestId, { url: p.request.url, bytes: 0 });
    if (method === "Network.loadingFinished" && got.has(p.requestId)) got.get(p.requestId).bytes = p.encodedDataLength;
    if (method === "Page.loadEventFired") loaded();
  });
  await tab.cdp("Page.navigate", { url });
  await load;
  for (let quiet = Date.now(), n = -1; Date.now() - quiet < 500; await pause(50)) if (n !== (n = [...got.values()].filter((x) => x.bytes).length)) quiet = Date.now();
  off();
  const m = await tab.run(`(() => { const p = performance.getEntriesByType("paint").find((x) => x.name === "first-contentful-paint"), n = performance.getEntriesByType("navigation")[0];
    return { ...__m, fcp: p ? p.startTime : 0, load: n.loadEventEnd, dom: document.querySelectorAll("*").length }; })()`);
  return { ...m, requests: got.size, kb: [...got.values()].reduce((n, x) => n + x.bytes, 0) / 1000, all: [...got.values()].sort((a, b) => b.bytes - a.bytes) };
}
const middle = (list) => list.sort((a, b) => a - b)[list.length >> 1];

async function main(args) {
  const opt = (n, d) => { const i = args.indexOf(n); return i < 0 ? d : args.splice(i, 2)[1]; };
  const url = opt("--url"), runs = +opt("--runs", 3), json = opt("--json"), one = opt("--page"), only = opt("--serve"), dir = resolve(args[0] || join(ROOT, "app/build/site"));
  if (only) { await serve(dir, +only); console.log(`http://127.0.0.1:${only}/ from ${dir}`); return; }
  const server = url ? null : await serve(dir), base = url || `http://127.0.0.1:${server.address().port}`, c = await chrome(), out = {};
  console.log(`${url || dir}, middle of ${runs}\n${"page".padEnd(20)} ${["requests", "KB", "again KB", "FCP ms", "LCP ms", "load ms", "CLS", "blocked", "elements"].map((x) => x.padStart(9)).join("")}`);
  try {
    for (const [kind, k] of Object.entries(KINDS)) for (const page of ["/", "/play/", "/creations/", "/guide/", "/install/", "/about/"].filter((p) => !one || p === one)) {
      const cold = [], warm = [], on = [];
      for (let i = 0; i < runs; i++) {
        const tab = await c.tab(k);
        await tab.cdp("Page.addScriptToEvaluateOnNewDocument", { source: WATCH });
        await tab.cdp("Network.emulateNetworkConditions", { offline: false, latency: k.net.latency, downloadThroughput: k.net.down, uploadThroughput: k.net.up });
        await tab.cdp("Emulation.setCPUThrottlingRate", { rate: k.cpu });
        cold.push(await visit(tab, base + page));
        if (page === "/play/") on.push(await tab.run(`new Promise((ok, no) => { const d = document.querySelector("#frame iframe").contentDocument, t = performance.now();
          d.getElementById("go").click(); const i = setInterval(() => { if (d.getElementById("start").hidden) { clearInterval(i); ok(performance.now() - t); } }, 5); setTimeout(() => no(new Error("it did not switch on")), 30000); })`));
        warm.push(await visit(tab, base + page));
        await tab.close();
      }
      const at = (n) => middle(cold.map((x) => x[n]));
      const row = { requests: at("requests"), kb: at("kb"), again: middle(warm.map((x) => x.kb)), fcp: at("fcp"), lcp: at("lcp"), load: at("load"), cls: at("cls"), blocked: at("long"), dom: at("dom"),
        what: cold[0].what, on: on.length ? middle(on) : undefined, all: cold[0].all };
      out[`${kind} ${page}`] = row;
      console.log(`${`${kind} ${page}`.padEnd(20)} ${[row.requests, row.kb.toFixed(0), row.again.toFixed(0), row.fcp.toFixed(0), row.lcp.toFixed(0), row.load.toFixed(0), row.cls.toFixed(3), row.blocked.toFixed(0), row.dom].map((x) => String(x).padStart(9)).join("")}` +
        `  ${row.what}${row.on === undefined ? "" : `, switched on in ${row.on.toFixed(0)} ms`}`);
    }
  } finally { await c.close(); if (server) { server.closeAllConnections(); server.close(); } }
  if (json) writeFileSync(json, JSON.stringify(out, null, 1));
}
if (process.argv[1] && resolve(process.argv[1]) === fileURLToPath(import.meta.url)) await main(process.argv.slice(2));
