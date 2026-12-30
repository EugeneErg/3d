// Собирает dist/law.html (удар) и dist/press.html (пресс), dist/trial.html (испытания), dist/crash.html (два бруска), dist/pillars.html (шар и столбы), dist/bench.html (замер на видеокарте). Запускать из корня.
import { execFileSync } from "node:child_process";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import { build } from "esbuild";
const here = "prototype/law/show/";
await mkdir("build", { recursive: true });
await mkdir("dist", { recursive: true });
for (const [name, core, page, html] of [["law", "bindings.cpp", "page.ts", "index.html"], ["press", "press.cpp", "press.ts", "press.html"], ["trial", "trial.cpp", "trial.ts", "trial.html"], ["crash", "crash.cpp", "crash.ts", "crash.html"], ["pillars", "pillars.cpp", "pillars.ts", "pillars.html"], ["bench", "../gpu/bench.cpp", "../gpu/bench.ts", "../gpu/bench.html"]]) {
  execFileSync(process.env.CLANG ?? "clang++", ["--target=wasm32", "-std=c++20", "-O3", "-ffast-math", "-fno-finite-math-only", "-msimd128", "-mbulk-memory", "-nostdlib", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fvisibility=hidden", "-Wl,--no-entry", "-Wl,--export=__wasm_call_ctors", "-Wl,--strip-all", "-Wl,--export-dynamic", "-Wl,-z,stack-size=1048576", here + core, "-o", `build/${name}.wasm`], { stdio: "inherit" });
  const made = await build({ entryPoints: [here + page], bundle: true, minify: true, write: false, format: "iife", target: "es2022", loader: { ".wasm": "binary", ".wgsl": "text" } });
  await writeFile(`dist/${name}.html`, (await readFile(here + html, "utf8")).replace("<!--app-->", () => `<script>${made.outputFiles[0].text}</script>`));
}
