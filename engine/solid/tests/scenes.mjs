// Видно ли что-нибудь после удара: ведём «Шар и столбы» той же программой, что ядро, и смотрим на тела, которые оно рисует.
// 31 декабря после удара исчезало всё: сцена не сбросила память о прошлой, а проверки закона сцен не видят.
// Запуск после сборки (npm run engine): node engine/solid/tests/scenes.mjs
import { readFileSync } from "node:fs";
const { instance: { exports: core } } = await WebAssembly.instantiate(readFileSync("build/core.wasm"), {}); core.__wasm_call_ctors();
const wide = [2.376, 1.404, 1.008]; let bad = 0;
for (const hit of [0, 1, 0]) {  // последний раз – на памяти прежних сцен, как у кнопки «Заново»
  core.begin(...wide); core.fence(0, 0, 0, 0, 1, 0); for (const a of [0, 2]) for (const far of [0, 1]) { const at = [0, 0, 0], out = [0, 0, 0]; at[a] = far * wide[a]; out[a] = 1 - 2 * far; core.fence(...at, ...out); }
  core.pull(1.2, -6.371e6, 0.5, 9.81 * 6.371e6 ** 2, 0); const kinds = [2790, 917, 2500, 7870, 11340, 970].map((density, k) => core.stuff(k, k, density));
  kinds.forEach((s, k) => core.put(s, 0.09, 0.32, 0.12, 0.24 + 0.38 * k, 0.32, 0.5, 0, 0, 0, 0.035, 0.1, 77123 + 911 * k));
  core.hurl(kinds[3], 0.24 + 0.38 * hit, 0.35, 0.85, 0.1, 0, 0, -11, 0.035); for (let t = 0, n = 0; t < 1.5 && n < 1e5; n++) t += core.live(1 / 60, 1);
  const n = core.lay(), f = new Float32Array(core.memory.buffer, core.records(), n * 32), u = new Uint32Array(f.buffer, f.byteOffset, n * 32), seams = new Uint32Array(core.memory.buffer, core.seams(), core.laid()); let lost = 0, seen = new Set(), odd = 0;
  for (let k = 0; k < n; k++) { const o = k * 32, at = [f[o], f[o + 1], f[o + 2]]; if (!at.every((v, a) => v > -0.03 && v < (a === 1 ? 6 : wide[a] + 0.03))) lost++; seen.add(f[o + 23]); for (let s = 0; s < u[o + 27]; s++) { const to = seams[u[o + 26] + s]; if (to) { const p = (to - 1) * 32; let back = false; for (let q = 0; q < u[p + 27]; q++) back ||= seams[u[p + 26] + q] === k + 1; if (!back) odd++; } } }
  const fine = n > 6 && lost === 0 && seen.size === 6 && odd === 0 && core.parts(hit) > 1; if (!fine) bad = 1;
  console.log(`  ${fine ? "верно " : "НЕТ   "} шар в столб ${hit}: тел для картинки ${n}, вне комнаты ${lost}, веществ ${seen.size} из 6, столб теперь из ${core.parts(hit)} кусков, разорванных продолжений ${odd}`);
}
process.exit(bad);
