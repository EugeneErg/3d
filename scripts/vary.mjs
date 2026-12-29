import { readFile, writeFile } from "node:fs/promises";
// Влияет ли число на ответ? Каждый вариант – та же страница, но в программах видеокарты одно число заменено.
// «случай» меняет только счётчик случайных чисел: разброс между ними – шум, с которым сравниваем остальное.
const seed = n => [["seed * 2654435761u", `seed * ${n}u`]];
const VARIANTS = {
  "как есть": [], "случай 1": seed(2246822519), "случай 2": seed(3266489917), "случай 3": seed(668265263),
  "мягкость ÷2": [["SOFT = 0.03;", "SOFT = 0.015;"]], "мягкость ×2": [["SOFT = 0.03;", "SOFT = 0.06;"]],

  "теснота ÷2": [["SCATTER = 1f;", "SCATTER = 0.5f;"]], "теснота ×2": [["SCATTER = 1f;", "SCATTER = 2f;"]],
  "газ сходится ÷2": [["0.02 * trusted", "0.01 * trusted"]], "газ сходится ×2": [["0.02 * trusted", "0.04 * trusted"]],
  "ветер ÷2": [["HASTE = 0.3;", "HASTE = 0.15;"]], "ветер ×2": [["HASTE = 0.3;", "HASTE = 0.6;"]],
};
// node scripts/vary.mjs папка – кладёт туда по странице на вариант. Дальше каждую: node scripts/gpu.mjs страница engine/tests/weigh.js итог
const [, , folder] = process.argv, page = await readFile("dist/engine.html", "utf8"); let n = 0;
for (const [name, pairs] of Object.entries(VARIANTS)) {
  let text = page;
  for (const [from, to] of pairs) { if (!text.includes(from)) throw new Error(`${name}: в странице нет «${from}»`); text = text.replaceAll(from, to); }
  await writeFile(`${folder}/${n}.html`, text); console.log(n++, name);
}
