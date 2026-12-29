// node prototype/trials/build.mjs → dist/strike.html (замер) и dist/blow.html (удар в настоящем времени)
import { build } from "esbuild"; import { readFile, writeFile, mkdir } from "node:fs/promises"; import { dirname, join } from "node:path"; import { fileURLToPath } from "node:url";
const here = dirname(fileURLToPath(import.meta.url)), out = join(here, "../../dist"); await mkdir(out, { recursive: true });
for (const [from, to] of [["speed", "strike"], ["show", "blow"]]) {
  const js = (await build({ entryPoints: [join(here, from, "page.ts")], bundle: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" }, minify: true })).outputFiles[0].text;
  await writeFile(join(out, `${to}.html`), (await readFile(join(here, from, "index.html"), "utf8")).replace("/*код*/", () => js));
}
