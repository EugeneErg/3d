import { chromium } from "playwright-core"; import { readFileSync } from "node:fs"; import { createServer } from "node:http";
const watch = readFileSync(new URL("./watch.js", import.meta.url), "utf8"), page = readFileSync("dist/engine.html", "utf8").replace("<head>", () => `<head><script>${watch}</script>`), task = readFileSync(process.argv[2], "utf8");
createServer((_, r) => { r.setHeader("content-type", "text/html; charset=utf-8"); r.end(page); }).listen(8123, "127.0.0.1");
const br = await chromium.launch({ channel: "chrome", args: ["--enable-unsafe-webgpu", "--ignore-gpu-blocklist", "--use-angle=metal"] }), p = await br.newPage({ viewport: { width: 390, height: 700 } });
p.on("console", m => console.log("консоль:", m.text().slice(0, 300))); await p.goto("http://127.0.0.1:8123/"); for (let i = 0; i < 60 && !await p.evaluate(() => !!globalThis.bench); i++) await new Promise(r => setTimeout(r, 500));
console.log("страница:", await p.evaluate(() => document.getElementById("say").textContent + " | " + document.getElementById("panel").textContent));
let broke = false; try { console.log("ИТОГ", JSON.stringify(await p.evaluate(`(async () => { const b = globalThis.bench; ${task} })()`), null, 1)); } catch (e) { console.log("сбой:", e.message); broke = true; }
const heard = await p.evaluate(() => (globalThis.TROUBLE || []).slice(0, 60)), card = heard.find(t => t.startsWith("карта:")) ?? "карты нет", trouble = heard.filter(t => t !== card); console.log(card + "\nОШИБКИ\n" + trouble.join("\n"));
// Программная видеокарта – не Apple: такой прогон ничего не доказывает, и молчать об этом нельзя.
if (!/apple/i.test(card)) console.log("НЕ APPLE: " + card); process.exit(broke || trouble.length || !/apple/i.test(card) ? 1 : 0);
