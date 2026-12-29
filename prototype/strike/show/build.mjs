// Собирает dist/strike-pair.html. Запускать из корня.
import { execFileSync } from "node:child_process";
import { mkdir, readFile, writeFile } from "node:fs/promises";
import { build } from "esbuild";
await mkdir("build", { recursive: true });
execFileSync(process.env.CLANG ?? "clang++", ["--target=wasm32", "-std=c++20", "-O3", "-ffast-math", "-fno-finite-math-only", "-msimd128", "-mbulk-memory", "-nostdlib", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fvisibility=hidden", "-Wl,--no-entry", "-Wl,--strip-all", "-Wl,--export-dynamic", "-Wl,-z,stack-size=262144", "-Icore/include", "prototype/strike/show/bindings.cpp", "-o", "build/strike.wasm"], { stdio: "inherit" });
const made = await build({ entryPoints: ["prototype/strike/show/page.ts"], bundle: true, minify: true, write: false, format: "iife", target: "es2022", loader: { ".wasm": "binary" } });
await mkdir("dist", { recursive: true });
await writeFile("dist/strike-pair.html", (await readFile("prototype/strike/show/index.html", "utf8")).replace("<!--app-->", () => `<script>${made.outputFiles[0].text}</script>`));
