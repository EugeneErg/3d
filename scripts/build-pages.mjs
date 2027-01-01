// Собирает общую страницу со всеми сценами: dist/pages/. Каждая сцена – своя страница, общая показывает одну из них. Запускать из корня.
import { execFileSync } from "node:child_process";
import { copyFile, mkdir, readFile, rm, writeFile } from "node:fs/promises";
import { build } from "esbuild";
execFileSync(process.execPath, ["scripts/build-engine.mjs"], { stdio: "inherit" });
const to = "dist/pages/";
await rm(to, { recursive: true, force: true }); await mkdir(to, { recursive: true });
const core = await readFile("dist/engine.html", "utf8"), version = core.match(/Версия [^<]+/)[0], name = `core-${version.match(/\d+/)[0]}-${version.match(/(\d+):(\d+)/).slice(1).join("")}.html`;
await copyFile("dist/engine.html", to + name);
// Прежнее имя ещё может быть в памяти телефона или в закладке: оттуда – сюда.
await writeFile(`${to}water.html`, `<!DOCTYPE html><meta charset="utf-8"><title>Физика вещества</title><script>location.replace("${name}" + location.hash)</script>`);
const made = await build({ entryPoints: ["pages/shell.ts"], bundle: true, minify: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" }, define: { CORE: JSON.stringify(name) } });
await writeFile(`${to}index.html`, (await readFile("pages/index.html", "utf8")).replace("<!--version-->", version).replace("<!--app-->", () => `<script>${made.outputFiles[0].text}</script>`));
