// Bundles everything into one self-contained page: dist/index.html
import { build } from "esbuild";
import { mkdir, readFile, writeFile } from "node:fs/promises";

const result = await build({
  entryPoints: ["web/src/main.ts"],
  bundle: true, minify: true, write: false, format: "iife", target: "es2022",
  loader: { ".wasm": "binary" },
});
const page = await readFile("web/index.html", "utf8");
await mkdir("dist", { recursive: true });
await writeFile("dist/index.html", page.replace("<!--app-->", () => `<script>${result.outputFiles[0].text}</script>`));
