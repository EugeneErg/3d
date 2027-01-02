// Сторож: в законах, счёте, мире и картинке не бывает числа без записи, откуда оно. Список – engine/laws/numbers.json.
// Вид: «природа» – постоянная; «опыт» – измеренная формула; «вывод» – следует из формулы; «способ» – свойство счёта, на ответ не влияет; «описание» – так устроена комната, камера или рука, а не закон; «костыль» – меняет ответ, а источника нет, его надо убрать; «на глаз» – источника нет, а влияет ли, не проверено (проверять: scripts/vary.mjs).
import { readFile, readdir } from "node:fs/promises";
const KINDS = ["природа", "опыт", "вывод", "способ", "описание", "костыль", "на глаз"], PLAIN = new Set(["0.5", "0.33333", "27", "24"]);
const list = JSON.parse(await readFile("engine/laws/numbers.json", "utf8")), bad = [], used = new Set();
// Описания: вещества, свет и сцены сами состоят из чисел, а records – раскладка памяти. Это данные, а не законы.
const DATA = new Set(["matter/substances.ts", "matter/lights.ts", "world/recipes.ts", "world/trials.ts", "world/heaps.ts", "world/airs.ts", "world/lab.ts", "world/bench.ts", "world/maze.ts", "world/records.ts", "world/records.wgsl"]);
for (const dir of ["engine/device", "engine/ways", "engine/math", "engine/matter", "engine/laws", "engine/world", "engine/ways/gpu", "engine/ways/cpu", "engine/ways/gpu/shore", "engine/body", "engine/view"]) for (const file of (await readdir(dir)).filter(f => /\.(wgsl|ts)$/.test(f))) {
  const key = `${dir.endsWith("shore") ? "shore" : dir.split("/")[1]}/${file}`, lines = (await readFile(`${dir}/${file}`, "utf8")).split("\n");
  if (DATA.has(key)) continue;
  // В TypeScript целые до тысячи – размеры памяти и номера, их не спрашиваем.
  const number = file.endsWith(".ts") ? /(?<![A-Za-z_0-9.])(\d+\.\d+(?:e-?\d+)?|\d+e-?\d+|\d{4,})(?![A-Za-z_0-9.])/g : /(?<![A-Za-z_0-9.])(\d+\.\d+(?:e-?\d+)?|\d+e-?\d+|\d{2,})[fu]?(?![A-Za-z_0-9.])/g;
  lines.forEach((line, i) => {
    const code = line.replace(/\/\/.*|\/\*.*?(\*\/|$)/g, "").replace(/@binding\(\d+\)/g, "").replace(/^\s*\*.*/, "");
    if (/atomicCompareExchangeWeak/.test(code)) bad.push(`${key}:${i + 1} – «сравнить и заменить»: на iPhone Safari не собирает такую программу`);
    if (/\bkg\[0u?\]|\bkind\[0u?\]/.test(code)) bad.push(`${key}:${i + 1} – «главное» вещество: ${code.trim().slice(0, 80)}`);
    // У числа с именем смысл есть всегда, каким бы простым оно ни было: имя и записываем. Номера полей и задач (…u) – не числа закона.
    const named = new Map([...code.matchAll(/\bconst ([A-Za-z_]+) = (-?\d+(?:\.\d+)?(?:e-?\d+)?)f?\s*[;,]/g)].map(([, name, n]) => [n, name]));
    if (file.endsWith('.wgsl')) for (const [n, name] of named) if (/^-?\d$/.test(n)) { const note = list[key]?.[name]; used.add(`${key} ${name}`); if (!note || !KINDS.some(k => note.startsWith(k + ':'))) bad.push(`${key}:${i + 1} – число ${name} не из списка: ${code.trim().slice(0, 80)}`); }
    for (const [, n] of code.matchAll(number)) {
      const tiny = Number(n) > 0 && Number(n) <= 0.001 && Math.abs(Math.log10(Number(n)) % 1) < 1e-9; // ровная степень десяти – чтобы не делить на ноль
      if (PLAIN.has(n) || (tiny && !named.has(n))) continue;
      const note = list[key]?.[n]; used.add(`${key} ${n}`);
      if (!note || !KINDS.some(k => note.startsWith(k + ":"))) bad.push(`${key}:${i + 1} – число ${n} не из списка: ${code.trim().slice(0, 80)}`);
    }
  });
}
// Закон твёрдого (engine/solid): тот же список, ключ «твёрдое/файл». Целые короче четырёх знаков – размеры и номера, если у них нет имени.
const SOLID = "engine/solid", debts = [];
for (const file of (await readdir(SOLID)).filter(f => f.endsWith(".hpp") && f !== "exact.hpp" && f !== "rigs.hpp" /* размеры машин – описание, как сцены */)) {
  const key = `твёрдое/${file}`, stuff = file === "stuffs.hpp";
  (await readFile(`${SOLID}/${file}`, "utf8")).split("\n").forEach((line, i) => {
    const code = line.replace(/\/\/.*/, "").replace(/#include.*/, ""), note = line.match(/\/\/\s*(.*)/)?.[1] ?? "";
    const found = [...code.matchAll(/(?<![A-Za-z_0-9.])(\d+\.\d+(?:e-?\d+)?|\d+e-?\d+|\d{4,})f?(?![A-Za-z_0-9.])/g)].map(m => m[1]);
    if (stuff) {  // у вещества источник стоит на той же строке
      if (!/[=(]\s*-?\d/.test(code)) return;
      if (!/^(опыт|память|подобрано)(:|$)/.test(note)) bad.push(`${key}:${i + 1} – у числа нет источника: ${code.trim().slice(0, 80)}`);
      else if (!note.startsWith("опыт")) debts.push([note.match(/^[а-яё]+/)[0], `  ${key}: ${code.trim().slice(0, 60)} – ${note.replace(/^\S+ /, "")}`]);
      return;
    }
    const named = [...code.matchAll(/constexpr (?:int|D|double|stiff::real) ([^;]*);/g)].flatMap(([, all]) => [...all.matchAll(/([A-Za-z_]+) = (\d+(?:\.\d+)?(?:e-?\d+)?)f?(?=\s*[,;]|$)/g)].map(m => m[1]));
    for (const n of new Set([...found.filter(n => !PLAIN.has(n) && !named.some(name => new RegExp(`\\b${name} = ${n.replace(".", "\\.")}f?\\b`).test(code))), ...named])) {
      const why = list[key]?.[n]; used.add(`${key} ${n}`);
      if (!why || !KINDS.some(k => why.startsWith(k + ":"))) bad.push(`${key}:${i + 1} – число ${n} не из списка: ${code.trim().slice(0, 80)}`);
    }
  });
}
// Плотность знают двое: паспорт вещества (matter/substances) и закон твёрдого, чтобы его опыты шли без страницы. Разойтись им нельзя.
{ const names = { granite: "Гранит", ice: "Вода", glass: "Стекло", iron: "Сталь", lead: "Свинец", rubber: "Резина", wood: "Сосна", mortar: "Раствор" }, passports = await readFile("engine/matter/substances.ts", "utf8"), strong = await readFile(`${SOLID}/stuffs.hpp`, "utf8");
  for (const [own, name] of Object.entries(names)) {
    const here = strong.match(new RegExp(`constexpr Matter ${own} = \\{[\\s\\S]*?\\.density = (\\d+)`))?.[1], there = passports.match(new RegExp(`name: "${name}"[^\\n]*? packs: (\\d+)`))?.[1];
    if (!here || here !== there) bad.push(`плотность «${name}»: в stuffs.hpp ${here}, в substances.ts ${there}`);
  } }
for (const [file, notes] of Object.entries(list)) for (const n of Object.keys(notes)) if (!used.has(`${file} ${n}`)) bad.push(`${file} – числа ${n} в коде уже нет, уберите из списка`);
if (bad.length) { console.error(bad.join("\n")); process.exit(1); }
if (process.argv.includes("--debts")) for (const kind of ["костыль", "на глаз"]) {
  const found = Object.entries(list).flatMap(([f, notes]) => Object.entries(notes).filter(([, w]) => w.startsWith(kind + ":")).map(([n, w]) => `  ${f} ${n} – ${w.slice(kind.length + 2)}`));
  console.log(`${kind}: ${found.length}\n${found.join("\n")}`);
}
if (process.argv.includes("--debts")) for (const kind of ["подобрано", "память"]) { const found = debts.filter(([k]) => k === kind).map(([, w]) => w); console.log(`${kind}: ${found.length}\n${found.join("\n")}`); }
