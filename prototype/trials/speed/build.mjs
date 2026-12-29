// node build.mjs → ../../../dist/strike.html
import { build } from "esbuild"; import { readFile, writeFile, mkdir } from "node:fs/promises"; import { dirname, join } from "node:path"; import { fileURLToPath } from "node:url";
const here = dirname(fileURLToPath(import.meta.url)), out = join(here, "../../../dist"); await mkdir(out, { recursive: true });
const js = (await build({ entryPoints: [join(here, "page.ts")], bundle: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" }, minify: true })).outputFiles[0].text;
await writeFile(join(out, "strike.html"), (await readFile(join(here, "index.html"), "utf8")).replace("/*код*/", () => js));
