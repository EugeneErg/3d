// Собирает общую страницу со всеми сценами: dist/pages/. Каждая сцена – своя страница, общая показывает одну из них. Запускать из корня.
import { execFileSync } from "node:child_process";
import { copyFile, mkdir, readFile, writeFile } from "node:fs/promises";
import { build } from "esbuild";
for (const part of ["prototype/law/show/build.mjs", "scripts/build-engine.mjs"]) execFileSync(process.execPath, [part], { stdio: "inherit" });
const to = "dist/pages/";
await mkdir(to, { recursive: true });
for (const [from, name] of [["pillars", "pillars"], ["trial", "trial"], ["crash", "crash"], ["law", "law"], ["engine", "water"]]) await copyFile(`dist/${from}.html`, `${to}${name}.html`);
const made = await build({ entryPoints: ["pages/shell.ts"], bundle: true, minify: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" } });
await writeFile(`${to}index.html`, (await readFile("pages/index.html", "utf8")).replace("<!--app-->", () => `<script>${made.outputFiles[0].text}</script>`));
