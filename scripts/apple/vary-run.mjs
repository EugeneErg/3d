// Считает величины из weigh.js для одного варианта. Каждая сцена – в новом браузере: видеокарта виртуальной машины иногда падает, тогда пробуем ещё раз.
import { chromium } from "playwright-core"; import { readFileSync } from "node:fs"; import { createServer } from "node:http"; import { swap, VARIANTS } from "./vary.mjs";
const SCENES = ["волна", "покой", "крышка", "вакуум", "кипение", "лабиринт"], TRIES = 8, variant = process.argv[2], sum = {};
const page = readFileSync("dist/engine.html", "utf8").replace("busy = false;", "busy = true;"), task = readFileSync(new URL("./weigh.js", import.meta.url), "utf8"); // мир стоит, пока его не попросят
createServer((_, r) => { r.setHeader("content-type", "text/html; charset=utf-8"); r.end(page); }).listen(8123, "127.0.0.1");
for (const only of SCENES) for (let n = 1; n <= TRIES; n++) {
  const br = await chromium.launch({ channel: "chrome", args: ["--enable-unsafe-webgpu", "--ignore-gpu-blocklist", "--use-angle=metal", "--disable-gpu-watchdog"] });
  try {
    const p = await br.newPage({ viewport: { width: 390, height: 700 } }); await p.addInitScript(swap, VARIANTS[variant]); await p.goto("http://127.0.0.1:8123/");
    await p.waitForFunction(() => !!globalThis.bench, null, { timeout: 30000 }); const got = await p.evaluate(`(async () => { const b = globalThis.bench, only = "${only}"; ${task} })()`);
    if (Object.values(got).some(v => v === null || Number.isNaN(v))) throw new Error("не число"); console.log(only, JSON.stringify(got)); Object.assign(sum, got); await br.close(); break;
  } catch (e) { console.log(`${only}, попытка ${n}: ${e.message.slice(0, 120)}`); await br.close().catch(() => {}); }
}
console.log("ИТОГ " + JSON.stringify(sum)); process.exit(0);
