import { chromium } from "playwright-core"; import { readFileSync } from "node:fs"; import { createServer } from "node:http"; import { swap, VARIANTS } from "./vary.mjs";
// node scripts/apple/run.mjs задание [вариант из vary.mjs]
const watch = readFileSync(new URL("./watch.js", import.meta.url), "utf8"), page = readFileSync("dist/engine.html", "utf8").replace("<head>", () => process.argv[3] ? "<head>" : `<head><script>${watch}</script>`), task = readFileSync(process.argv[2], "utf8");
createServer((_, r) => { r.setHeader("content-type", "text/html; charset=utf-8"); r.end(page); }).listen(8123, "127.0.0.1");
const br = await chromium.launch({ channel: "chrome", args: ["--enable-unsafe-webgpu", "--ignore-gpu-blocklist", "--use-angle=metal", "--disable-gpu-watchdog"] }), p = await br.newPage({ viewport: { width: 390, height: 700 } });
p.on("console", m => console.log("консоль:", m.text().slice(0, 300))); const variant = process.argv[3]; if (variant) await p.addInitScript(swap, VARIANTS[variant]);
await p.goto("http://127.0.0.1:8123/"); for (let i = 0; i < 60 && !await p.evaluate(() => !!globalThis.bench); i++) await new Promise(r => setTimeout(r, 500));
console.log("страница:", await p.evaluate(() => document.getElementById("say").textContent + " | " + document.getElementById("panel").textContent));
try { console.log("ИТОГ", JSON.stringify(await p.evaluate(`(async () => { const b = globalThis.bench; ${task} })()`), null, 1)); } catch (e) { console.log("сбой:", e.message); }
console.log("ОШИБКИ\n" + await p.evaluate(() => (globalThis.TROUBLE || []).slice(0, 60).join("\n"))); process.exit(0);
