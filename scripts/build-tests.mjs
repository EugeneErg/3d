// Проверки твёрдых тел. Форма – сразу здесь, движение – страницей dist/fall.html: ей нужна видеокарта.
import { build } from "esbuild";
import { mkdir, writeFile } from "node:fs/promises";
const pack = (entry, format, more = {}) => build({ entryPoints: [entry], bundle: true, write: false, format, target: "es2022", loader: { ".wgsl": "text" }, ...more }).then(r => r.outputFiles[0].text);
await mkdir("dist", { recursive: true });
await writeFile("dist/fall.html", `<!doctype html><meta charset="utf-8"><script>${await pack("engine/tests/fall.ts", "iife")}</script>`);
await writeFile("dist/body.mjs", await pack("engine/tests/body.ts", "esm", { platform: "node" }));
await import("../dist/body.mjs");
