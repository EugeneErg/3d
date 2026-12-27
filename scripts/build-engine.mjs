// Собирает новое ядро в одну страницу: dist/engine.html
import { build } from "esbuild";
import { mkdir, readFile, writeFile } from "node:fs/promises";

const result = await build({
  entryPoints: ["engine/page/main.ts"], bundle: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" },
});
const page = await readFile("engine/page/index.html", "utf8");
await mkdir("dist", { recursive: true });
await writeFile("dist/engine.html", page.replace("<!--app-->", () => `<script>${result.outputFiles[0].text}</script>`));
