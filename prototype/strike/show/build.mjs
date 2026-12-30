// Собирает dist/strike-pair.html: прежний мир (выпуск WAS) рядом с нынешним. Запускать из корня.
import { execFileSync } from "node:child_process";
import { mkdir, readFile, rm, writeFile } from "node:fs/promises";
import { build } from "esbuild";
const WAS = process.env.WAS ?? "56ea1c9";  // до правок удара
await rm("build/was", { recursive: true, force: true });
await mkdir("build/was", { recursive: true });
execFileSync("bash", ["-c", `git archive ${WAS} core | tar -x -C build/was`]);
for (const [core, out] of [["build/was/core", "was"], ["core", "now"]])
  execFileSync(process.env.CLANG ?? "clang++", ["--target=wasm32", "-std=c++20", "-O3", "-ffast-math", "-fno-finite-math-only", "-msimd128", "-mbulk-memory", "-nostdlib", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fvisibility=hidden", "-Wl,--no-entry", "-Wl,--strip-all", "-Wl,--export-dynamic", "-Wl,-z,stack-size=262144", `-I${core}/include`, `-I${core}/src`, "prototype/strike/show/bindings.cpp", "-o", `build/strike-${out}.wasm`], { stdio: "inherit" });
const made = await build({ entryPoints: ["prototype/strike/show/page.ts"], bundle: true, minify: true, write: false, format: "iife", target: "es2022", loader: { ".wasm": "binary" } });
await mkdir("dist", { recursive: true });
await writeFile("dist/strike-pair.html", (await readFile("prototype/strike/show/index.html", "utf8")).replace("<!--app-->", () => `<script>${made.outputFiles[0].text}</script>`));
