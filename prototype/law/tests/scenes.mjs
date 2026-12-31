// Видно ли что-нибудь после удара: считаем «Четыре куба» так, как их считает страница, и смотрим на то, что она рисует.
// 31 декабря после удара исчезало всё: сцена не сбросила память о том, кто уже уехал в мир, а проверки закона страниц не видят.
// Запуск после сборки (npm run pages): node prototype/law/tests/scenes.mjs
import { readFileSync } from "node:fs";
const { instance: { exports: core } } = await WebAssembly.instantiate(readFileSync("build/law.wasm"), {}); core.__wasm_call_ctors();
let bad = 0;
for (const dice of [77123, 85042]) {  // второй раз – на той же памяти, как у кнопки «Удар»
  core.open(10, 0.012, 0.02, dice);
  for (let k = 0; k < 4; k++) while (!core.think(k, 8));
  for (let t = 0; t < 0.3;) t = core.foresee();
  core.show(0.28);
  // Потолка нет: резину и крошку подбрасывает.
  const seen = [0, 0, 0, 0], n = core.drawCorners(-1, 0), a = new Float32Array(core.memory.buffer, core.corners(), n * 11);
  for (let i = 0; i < n; i++) if ([0, 1, 2].every((q) => a[i * 11 + q] > -0.02 && a[i * 11 + q] < (q === 1 ? 6 : 0.62))) seen[Math.floor(a[i * 11 + 9])]++;
  const balls = core.drawBalls(-1), lost = n - seen.reduce((x, y) => x + y), fine = seen.every((c) => c > 100) && balls === 4 && lost === 0;
  if (!fine) bad = 1;
  console.log(`  ${fine ? "верно " : "НЕТ   "} четыре куба через 0,28 с, нарезка ${dice}: углов над полом комнаты ${seen.join(", ")}, вне её ${lost}, шаров ${balls}`);
}
process.exit(bad);
