// Запускает engine.html в отдельном скрытом Chrome на настоящей видеокарте.
// node scripts/gpu.mjs <страница.html> <проверка.js> <имя результата> [ширинаxвысота]
import { spawn } from "node:child_process";
import { createServer } from "node:http";
import { mkdtempSync, readFileSync, rmSync, writeFileSync } from "node:fs";
import { tmpdir } from "node:os";
import { join } from "node:path";

const [, , page, script, name, size = "390x760"] = process.argv;
const [width, height] = size.split("x").map(Number);
const server = createServer((_, r) => { r.setHeader("content-type", "text/html; charset=utf-8"); r.end(readFileSync(page)); });
await new Promise(r => server.listen(0, "127.0.0.1", r));
const profile = mkdtempSync(join(tmpdir(), "w3d-"));
const chrome = spawn(process.env.CHROME ?? "C:/Program Files/Google/Chrome/Application/chrome.exe", ["--headless=new", "--remote-debugging-port=0", `--user-data-dir=${profile}`,
  "--no-first-run", "--enable-unsafe-webgpu", "--force-high-performance-gpu", "--disable-gpu-watchdog", "about:blank"], { stdio: ["ignore", "ignore", "pipe"] });
const stop = code => { chrome.kill(); server.close(); setTimeout(() => { try { rmSync(profile, { recursive: true, force: true }); } catch {} process.exit(code); }, 800); };
const limit = setTimeout(() => { console.log("TIMEOUT"); stop(2); }, 240_000);
try {
  const root = await new Promise((ok, no) => { let s = ""; chrome.stderr.on("data", d => { s += d; const m = s.match(/ws:\/\/\S+/); if (m) ok(m[0]); }); chrome.on("exit", () => no(new Error("chrome exited: " + s.slice(-400)))); });
  const ws = new WebSocket(root); await new Promise((ok, no) => { ws.onopen = ok; ws.onerror = no; });
  let id = 0; const wait = new Map(); let session, grumbles = 0;
  ws.onmessage = e => {
    const m = JSON.parse(e.data);
    if (m.id) { wait.get(m.id)?.(m); wait.delete(m.id); }
    else if (m.method === "Runtime.consoleAPICalled" || m.method === "Runtime.exceptionThrown") (grumbles++, console.log("LOG", JSON.stringify(m.params.exceptionDetails?.exception?.description ?? m.params.args?.map(a => a.value)).slice(0, 500)));
  };
  const send = (method, params = {}) => new Promise(ok => { const n = ++id; wait.set(n, ok); ws.send(JSON.stringify({ id: n, method, params, sessionId: session })); });
  const { result: { targetId } } = await send("Target.createTarget", { url: "about:blank" });
  session = (await send("Target.attachToTarget", { targetId, flatten: true })).result.sessionId;
  await send("Runtime.enable"); await send("Page.enable");
  await send("Emulation.setDeviceMetricsOverride", { width, height, deviceScaleFactor: 2, mobile: false });
  await send("Page.navigate", { url: `http://localhost:${server.address().port}/` });
  await new Promise(r => setTimeout(r, 1500));
  const t = performance.now();
  const { result } = await send("Runtime.evaluate", { awaitPromise: true, returnByValue: true, expression:
    `(async()=>{for(let i=0;i<100&&!globalThis.bench;i++)await new Promise(r=>setTimeout(r,100));const b=globalThis.bench;if(!b)return {error:document.body.innerText};${readFileSync(script, "utf8")}})()` });
  const value = result.exceptionDetails ? { error: result.exceptionDetails.exception?.description } : result.result.value;
  (value?.shots ?? []).forEach((s, i) => writeFileSync(`${name}_${i}.png`, Buffer.from(s.split(",")[1], "base64")));
  if (value) delete value.shots;
  console.log(JSON.stringify(value)); console.log(`seconds ${((performance.now() - t) / 1000).toFixed(1)}`);
  if (grumbles) console.log(`BAD  видеокарта или страница пожаловались, раз: ${grumbles}`);
  clearTimeout(limit); stop(grumbles ? 3 : 0);
} catch (e) { console.log("ERR", e.message); stop(1); }
