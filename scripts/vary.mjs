import { readFile, writeFile } from "node:fs/promises";
// Влияет ли число на ответ? Каждый вариант – та же страница, но в программах видеокарты одно число заменено.
// «случай» меняет только счётчик случайных чисел: разброс между ними – шум, с которым сравниваем остальное.
const seed = n => [["seed * 2654435761u", `seed * ${n}u`]];
const VARIANTS = {
  "как есть": [], "случай 1": seed(2246822519), "случай 2": seed(3266489917), "случай 3": seed(668265263),
  "мягкость ÷2": [["SOFT = 0.03;", "SOFT = 0.015;"]], "мягкость ×2": [["SOFT = 0.03;", "SOFT = 0.06;"]],

  "теснота ÷2": [["SCATTER = 1f;", "SCATTER = 0.5f;"]], "теснота ×2": [["SCATTER = 1f;", "SCATTER = 2f;"]],
  "газ сходится ÷2": [["0.02 * trusted", "0.01 * trusted"]], "газ сходится ×2": [["0.02 * trusted", "0.04 * trusted"]],
  "поверхность в клетке ÷2": [["clamp(t, 0.02, 1f)", "clamp(t, 0.01, 1f)"]], "поверхность в клетке ×2": [["clamp(t, 0.02, 1f)", "clamp(t, 0.04, 1f)"]],
  "пустота клетки ÷2": [["fullness - 1, -0.3, 4)", "fullness - 1, -0.15, 4)"]], "пустота клетки ×2": [["fullness - 1, -0.3, 4)", "fullness - 1, -0.6, 4)"]],
  "поправка объёма ÷2": [["GENTLY = 0.25;", "GENTLY = 0.125;"]], "поправка объёма ×2": [["GENTLY = 0.25;", "GENTLY = 0.5;"]],
  "место газа ÷2": [["0.3 * volume) * GENTLY", "0.3 * volume) * 0.125"]], "место газа ×2": [["0.3 * volume) * GENTLY", "0.3 * volume) * 0.5"]],
  "полость ÷2": [["< 0.05 * (absolute", "< 0.025 * (absolute"]], "полость ×2": [["< 0.05 * (absolute", "< 0.1 * (absolute"]],
  "легче от пузырей ÷2": [["min(room[i].z, 0.8)", "min(room[i].z, 0.4)"]], "легче от пузырей ×1,2": [["min(room[i].z, 0.8)", "min(room[i].z, 0.95)"]],
  "туман падает ÷2": [["world.lapse / s, 0.3)", "world.lapse / s, 0.15)"]], "туман падает ×2": [["world.lapse / s, 0.3)", "world.lapse / s, 0.6)"]],
  "сушка ÷2": [["min(out, 0.3 * have)", "min(out, 0.15 * have)"], ["-0.12 * max(air", "-0.06 * max(air"]], "сушка ×1,3": [["min(out, 0.3 * have)", "min(out, 0.6 * have)"], ["-0.12 * max(air", "-0.16 * max(air"]],
  "кипение ÷2": [["min(most * b.vapour[k], 0.3 *", "min(most * b.vapour[k], 0.15 *"], ["-0.9 * have, 0.3 *", "-0.45 * have, 0.15 *"]], "кипение ×2": [["min(most * b.vapour[k], 0.3 *", "min(most * b.vapour[k], 0.6 *"]],
  "роса ÷2": [["most = 0.15 *", "most = 0.075 *"], ["-0.03 * has", "-0.015 * has"]], "роса ×2": [["most = 0.15 *", "most = 0.3 *"], ["-0.03 * has", "-0.06 * has"]],
  "унос газа ÷2": [["min(1f, 0.6 / max(out", "min(1f, 0.3 / max(out"]], "газ в узкой клетке ÷2": [["lift[i].z, 0.25", "lift[i].z, 0.125"], ["lift[src].z, 0.25", "lift[src].z, 0.125"]],
  "тепло внутри клетки ÷2": [["const SAFE = 0.25;", "const SAFE = 0.125;"]], "тепло внутри клетки ×2": [["const SAFE = 0.25;", "const SAFE = 0.5;"]],
  "среднее давление ÷2": [["min(world.dt * 60, 1f)", "min(world.dt * 30, 1f)"]], "среднее давление ×2": [["min(world.dt * 60, 1f)", "min(world.dt * 120, 1f)"]],
  "сдвиг частиц ÷2": [["const HOP = 0.25;", "const HOP = 0.125;"]], "сдвиг частиц ×2": [["const HOP = 0.25;", "const HOP = 0.5;"]],
  "ветер ÷2": [["HASTE = 0.3;", "HASTE = 0.15;"]], "ветер ×2": [["HASTE = 0.3;", "HASTE = 0.6;"]],
};
// node scripts/vary.mjs папка – кладёт туда по странице на вариант. Дальше каждую: node scripts/gpu.mjs страница engine/tests/weigh.js итог
const [, , folder] = process.argv, page = await readFile("dist/engine.html", "utf8"); let n = 0;
for (const [name, pairs] of Object.entries(VARIANTS)) {
  let text = page;
  for (const [from, to] of pairs) { if (!text.includes(from)) throw new Error(`${name}: в странице нет «${from}»`); text = text.replaceAll(from, to); }
  await writeFile(`${folder}/${n}.html`, text); console.log(n++, name);
}
