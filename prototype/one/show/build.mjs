// node prototype/one/show/build.mjs папка_с_записями → dist/film.html. Записи делает tests/film.cpp.
import { build } from "esbuild"; import { readFile, readdir, writeFile, mkdir } from "node:fs/promises"; import { dirname, join } from "node:path"; import { fileURLToPath } from "node:url";
const here = dirname(fileURLToPath(import.meta.url)), out = join(here, "../../../dist"), from = process.argv[2]; await mkdir(out, { recursive: true });
const REELS = [["granite", "Гранит", [140, 116, 104]], ["glass", "Стекло", [104, 160, 146]], ["ice", "Лёд", [150, 186, 212]], ["steel", "Сталь", [104, 110, 120]], ["rubber", "Резина", [62, 62, 66]]];
const made = await readdir(from), reels = await Promise.all(REELS.filter(([name]) => made.includes(`F${name}.film`)).map(async ([name, title, tint]) => ({ title, tint, say: `${title}. Стальной шар 33 кг, 11 м/с. Запись нового расчёта.`, film: (await readFile(join(from, `F${name}.film`))).toString("base64") })));
const js = (await build({ entryPoints: [join(here, "page.ts")], bundle: true, write: false, format: "iife", target: "es2022", loader: { ".wgsl": "text" }, minify: true })).outputFiles[0].text;
await writeFile(join(out, "film.html"), (await readFile(join(here, "index.html"), "utf8")).replace("/*записи*/", () => JSON.stringify(reels)).replace("/*код*/", () => js));
