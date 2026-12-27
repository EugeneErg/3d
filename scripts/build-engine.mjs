// Собирает новое ядро в одну страницу: dist/engine.html
import { build } from "esbuild";
import { execSync } from "node:child_process";
import { mkdir, readFile, writeFile } from "node:fs/promises";

const result = await build({
  entryPoints: ["engine/page/main.ts"], bundle: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" },
});
const page = await readFile("engine/page/index.html", "utf8");
await mkdir("dist", { recursive: true });
// Номер растёт с каждой правкой ядра, время – чтобы отличить две сборки одного номера.
const number = Number(execSync("git rev-list --count HEAD -- engine")) + (execSync("git status --porcelain engine").toString() ? 1 : 0);
const time = new Intl.DateTimeFormat("ru", { day: "numeric", month: "long", hour: "2-digit", minute: "2-digit", timeZone: "UTC" }).format(new Date());
await writeFile("dist/engine.html", page.replace("<!--version-->", `Версия ${number} · ${time} UTC`).replace("<!--app-->", () => `<script>${result.outputFiles[0].text}</script>`));
