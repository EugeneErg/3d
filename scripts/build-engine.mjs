// Собирает новое ядро в одну страницу: dist/engine.html
import { build } from "esbuild";
import { execFileSync, execSync } from "node:child_process";
import { mkdir, readFile, writeFile } from "node:fs/promises";

// Твёрдое считает процессор: его программа на C++ едет внутри страницы.
await mkdir("build", { recursive: true });
for (const [code, name] of [["law", "core"], ["lab", "lab"]]) execFileSync(process.env.CLANG ?? "clang++", ["--target=wasm32", "-std=c++20", "-O3", "-ffast-math", "-fno-finite-math-only", "-msimd128", "-mbulk-memory", "-nostdlib", "-fno-exceptions", "-fno-rtti", "-fno-threadsafe-statics", "-fvisibility=hidden", "-Wl,--no-entry", "-Wl,--export=__wasm_call_ctors", "-Wl,--strip-all", "-Wl,--export-dynamic", "-Wl,-z,stack-size=1048576", `engine/ways/cpu/${code}.cpp`, "-o", `build/${name}.wasm`], { stdio: "inherit" });
const result = await build({
  entryPoints: ["engine/page/main.ts"], bundle: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text", ".wasm": "binary" },
});
const page = await readFile("engine/page/index.html", "utf8");
await mkdir("dist", { recursive: true });
// Номер растёт с каждой правкой ядра, время – чтобы отличить две сборки одного номера.
const number = Number(execSync("git rev-list --count HEAD -- engine")) + (execSync("git status --porcelain engine").toString() ? 1 : 0);
const time = new Intl.DateTimeFormat("ru", { day: "numeric", month: "long", hour: "2-digit", minute: "2-digit", timeZone: "UTC" }).format(new Date());
await writeFile("dist/engine.html", page.replace("<!--version-->", `Версия ${number} · ${time} UTC`).replace("<!--app-->", () => `<script>${result.outputFiles[0].text}</script>`));
