// Сторож: в законах, счёте, мире и картинке не бывает числа без записи, откуда оно. Список – engine/laws/numbers.json.
// Вид: «природа» – постоянная; «опыт» – измеренная формула; «вывод» – следует из формулы; «способ» – свойство счёта, на ответ не влияет; «описание» – так устроена комната, камера или рука, а не закон; «на глаз» – долг, его надо убрать.
import { readFile, readdir } from "node:fs/promises";
const KINDS = ["природа", "опыт", "вывод", "способ", "описание", "на глаз"], PLAIN = new Set(["0.5", "0.25", "1.5", "0.33333", "27", "24"]);
const list = JSON.parse(await readFile("engine/laws/numbers.json", "utf8")), bad = [], used = new Set();
// Описания: вещества, свет и сцены сами состоят из чисел, а records – раскладка памяти. Это данные, а не законы.
const DATA = new Set(["matter/substances.ts", "matter/lights.ts", "matter/looks.ts", "world/recipes.ts", "world/trials.ts", "world/maze.ts", "world/records.ts", "world/records.wgsl"]);
for (const dir of ["engine/math", "engine/matter", "engine/laws", "engine/world", "engine/ways/gpu", "engine/view"]) for (const file of (await readdir(dir)).filter(f => /\.(wgsl|ts)$/.test(f))) {
  const key = `${dir.split("/")[1]}/${file}`, lines = (await readFile(`${dir}/${file}`, "utf8")).split("\n");
  if (DATA.has(key)) continue;
  // В TypeScript целые до тысячи – размеры памяти и номера, их не спрашиваем.
  const number = file.endsWith(".ts") ? /(?<![A-Za-z_0-9.])(\d+\.\d+(?:e-?\d+)?|\d+e-?\d+|\d{4,})(?![A-Za-z_0-9.])/g : /(?<![A-Za-z_0-9.])(\d+\.\d+(?:e-?\d+)?|\d+e-?\d+|\d{2,})[fu]?(?![A-Za-z_0-9.])/g;
  lines.forEach((line, i) => {
    const code = line.replace(/\/\/.*|\/\*.*?(\*\/|$)/g, "").replace(/^\s*\*.*/, "");
    if (/atomicCompareExchangeWeak/.test(code)) bad.push(`${key}:${i + 1} – «сравнить и заменить»: на iPhone Safari не собирает такую программу`);
    if (/\bkg\[0u?\]|\bkind\[0u?\]/.test(code)) bad.push(`${key}:${i + 1} – «главное» вещество: ${code.trim().slice(0, 80)}`);
    for (const [, n] of code.matchAll(number)) {
      if (PLAIN.has(n) || (Number(n) > 0 && Number(n) <= 0.001)) continue; // малое – только чтобы не делить на ноль
      const note = list[key]?.[n]; used.add(`${key} ${n}`);
      if (!note || !KINDS.some(k => note.startsWith(k + ":"))) bad.push(`${key}:${i + 1} – число ${n} не из списка: ${code.trim().slice(0, 80)}`);
    }
  });
}
for (const [file, notes] of Object.entries(list)) for (const n of Object.keys(notes)) if (!used.has(`${file} ${n}`)) bad.push(`${file} – числа ${n} в коде уже нет, уберите из списка`);
if (bad.length) { console.error(bad.join("\n")); process.exit(1); }
const debts = Object.entries(list).flatMap(([f, notes]) => Object.entries(notes).filter(([, w]) => w.startsWith("на глаз")).map(([n, w]) => `  ${f} ${n} – ${w.slice(9)}`));
if (process.argv.includes("--debts")) console.log(`Чисел на глаз: ${debts.length}\n${debts.join("\n")}`);
