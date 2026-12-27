// Проверки ядра на видеокарте. Запуск: node scripts/gpu.mjs dist/engine.html engine/tests/world.js итог
// Каждая: имя, что намерено, предел. Пределы – с запасом от ответа, который известен, а не от того, что вышло.
b.stop(); await new Promise(r => setTimeout(r, 300));
const out = [], only = globalThis.ONLY, say = (name, value, ok, need) => out.push(`${ok ? "ok  " : "BAD "} ${name}: ${value} (надо ${need})`);
const set = (id, v) => { const e = document.getElementById(id); e.value = v; e.dispatchEvent(new Event("change")); };
const look = async () => {
  const p = await b.read(), v = await b.read("motion"); let e = 0, h = 0, n = 0, top = 0;
  for (let i = 0; i < p.length / 4; i++) { if (p[i * 4 + 1] < -9) continue; const q = v[i * 12] ** 2 + v[i * 12 + 4] ** 2 + v[i * 12 + 8] ** 2; e += q; h += 9.81 * p[i * 4 + 1]; n++; top = Math.max(top, q); }
  return { rms: 1000 * Math.sqrt(e / n), max: Math.sqrt(top), energy: (e / 2 + h) / n, n };
};
const total = a => a.given.map((g, k) => a.homes.reduce((s, h) => s + h[k], 0) - g);
const swipe = async (at, speed, radius) => { for (let k = 0; k < 20; k++) { b.hand({ at: at(k / 20), speed, radius, way: [-.49, -.35, -.8], force: 25000 }); await b.run(1); } b.hand(null); };
const check = async (name, body) => { if (only && !only.includes(name)) return; const t = performance.now(); try { await body(); } catch (e) { say(name, e.message, false, "без ошибки"); } out.push(`     ${name} ${((performance.now() - t) / 1000).toFixed(0)} с`); };

await check("покой", async () => {
  b.build(b.calm(120000)); await b.run(480); const a = await look(); say("нетронутая вода, мм/с", a.rms.toFixed(2), a.rms < 1, "< 1");
  await swipe(t => [.95, .05 + t, .45], [0, 3, 0], .1); await b.run(1500); const c = await look(); say("через 25 с после взмаха, мм/с", c.rms.toFixed(0), c.rms < 80, "< 80");
});
await check("волна", async () => {
  const s = b.calm(120000), H = s.size, L = (s.cells[0] - 2) * H, k = Math.PI / L, d = .388, w = Math.sqrt(9.81 * k * Math.tanh(k * d)), A = .09, f = s.start();
  for (let i = 0; i < f.length; i += 6) { const x = f[i] - H, y = f[i + 1] - H; f[i + 3] = A * w * Math.cosh(k * y) / Math.sinh(k * d) * Math.sin(k * x); f[i + 4] = -A * w * Math.sinh(k * y) / Math.sinh(k * d) * Math.cos(k * x); }
  s.start = () => f; b.build(s); const step = Math.round(120 * Math.PI / w / 12), e = []; let was = 0, left = 0;
  for (const t of [3, 20, 40]) { await b.run(t * 60 - was); was = t * 60; let q = 0, l; for (let j = 0; j < 12; j++) { await b.run(step); was += step; l = await look(); q += l.energy / 12; } e.push(q); left = l.n; }
  say("энергия большой волны, Дж/кг", e.map(q => q.toFixed(4)).join(" "), e[1] < e[0] && e[2] < e[1], "только убывает"); const m = (await b.audit()).homes[0]; say("воздуха в воде, г", (m[1] * 1e3).toFixed(2), m[1] < 1e-6, "0"); say("частиц осталось", left, left === f.length / 6, String(f.length / 6));
});
const vessel = (scene, top, dry, pull, what = 0) => { document.getElementById("what").selectedIndex = what; set("pull", pull); set("top", top); set("dry", dry); b.open(scene); b.stop(); };
await check("крышка", async () => {
  vessel("void", "Холодная крышка", "0", "Земля"); await b.run(300); const a = await look(); say("пустота, не испаряется, мм/с", a.rms.toFixed(2), a.rms < 0.5, "< 0,5");
  const m = b.scene().cells.map(c => c * b.scene().size / 2); await swipe(t => [m[0] - .13 + t * .26, .1, m[2]], [1.2, 0, 0], .04); await b.run(2400); const c = await look(); say("через 40 с после пальца, мм/с", c.rms.toFixed(0), c.rms < 45, "< 45, затихает");
  vessel("void", "Холодная крышка", "1", "Земля"); await b.run(1500); const e = await look(), g = (await b.audit()).homes[1][0] * 1e3; say("испаряется под крышкой, мм/с", e.rms.toFixed(1), e.rms < 15, "< 15"); say("пара под крышкой, г", g.toFixed(3), g > .13 && g < .35, "около 0,25: насыщение при 20 °C");
});
await check("вакуум", async () => {
  vessel("void", "Сетка сверху", "1", "Земля"); const f = await b.audit(), m0 = f.homes[0][0], z = total(f); let q, worst = 0;
  for (let k = 0; k < 6; k++) { await b.run(180); worst = Math.max(worst, (await look()).max); } q = await b.audit();
  const kg = q.homes[0][0], t = (q.homes[0][8] / kg - 334e3) / 4186, need = m0 * 4186 * (20 - t) / 2.48e6, lost = m0 - kg;
  say("вакуум остудил до, °C", t.toFixed(1), t < 12, "< 12"); say("испарилось на джоуль против формулы", (lost / need).toFixed(3), Math.abs(lost / need - 1) < .08, "1 ± 0,08"); say("самая быстрая частица, м/с", worst.toFixed(1), worst < 12, "< 12"); say("пропало воды, мг", ((total(q)[0] - z[0]) * 1e6).toFixed(0), Math.abs(total(q)[0] - z[0]) < 5e-5, "± 50");
});
await check("к центру", async () => {
  for (const top of ["Холодная крышка", "Верх открыт"]) { vessel("pot", top, "1", "К центру"); const f = total(await b.audit()); let worst = 0; for (let k = 0; k < 4; k++) { await b.run(90); worst = Math.max(worst, (await look()).max); } const g = total(await b.audit()); say(`${top}, м/с`, worst.toFixed(1), worst < 4, "< 4"); say(`${top}, пропало, мг`, ((g[0] - f[0]) * 1e6).toFixed(0), Math.abs(g[0] - f[0]) < 5e-5, "± 50"); }
});
await check("кипение", async () => {
  ["Вода", "Спирт", "Ртуть", "Выдуманное"].forEach(() => 0);
  for (let w = 0; w < 4; w++) { b.build(b.pot(b.SUBSTANCES[w], 1, b.SUBSTANCES[w].boils - 1.5, 80000, "open")); const f = await b.audit(), t0 = total(f); await b.run(600); const a = await b.audit(), t = total(a), v = await look(), kg = f.homes[0][0];
    say(`${b.SUBSTANCES[w].name}: пропало, доля`, ((t[0] - t0[0]) / kg).toExponential(1), Math.abs(t[0] - t0[0]) / kg < 1e-5, "< 1e-5"); say(`${b.SUBSTANCES[w].name}: пропало тепла, Дж`, (t[8] - t0[8]).toFixed(0), Math.abs(t[8] - t0[8]) < 60, "± 60 из 72 тысяч"); say(`${b.SUBSTANCES[w].name}: м/с`, v.max.toFixed(1), v.max < 5, "< 5"); }
});
await check("смесь", async () => {
  // Порядок веществ не должен ничего менять: ядро не знает, какое из них главное.
  const boil = async s => { b.build(s); await b.run(400); const a = await b.audit(); return a; };
  const at = [2, 3, 0, 1], one = b.pot(b.SUBSTANCES[0], 1, 371.65, 80000, "open"), a = await boil(one), other = b.pot(b.SUBSTANCES[0], 1, 371.65, 80000, "open");
  const move = l => { const o = []; at.forEach((to, k) => { o[to] = l[k]; }); return o; };
  other.kinds = move(other.kinds); other.pours = move(other.pours); other.thick = move(other.thick); other.air = move(other.air); other.made = other.made.map(k => at[k]);
  const c = await boil(other), away = q => q.homes[5], x = away(a)[0], y = away(c)[at[0]], h = a.homes[0][8], g = c.homes[0][8];
  say("пара ушло при другом порядке веществ, г", `${(x * 1e3).toFixed(2)} и ${(y * 1e3).toFixed(2)}`, Math.abs(x / y - 1) < .1, "одинаково"); say("тепла в воде, кДж", `${(h / 1e3).toFixed(1)} и ${(g / 1e3).toFixed(1)}`, Math.abs(h / g - 1) < 1e-3, "одинаково");
  // Спирт с водой, поровну по массе: спирт уходит первым.
  const mix = b.pot(b.SUBSTANCES[0], 1, 352, 80000, "open"); mix.kinds = [...mix.kinds, b.SUBSTANCES[1]]; mix.pours = [.5, 0, 0, 0, .5]; mix.thick = [...mix.thick, 0]; mix.air = [...mix.air, 0];
  b.build(mix); const f = await b.audit(); await b.run(900); const e = await b.audit(), lost = k => f.homes[0][k] - e.homes[0][k], z = total(f), t = total(e), v = await look();
  // Рауль при 80 °C: давления 0,47 и 1,07 атм, доли молекул 0,72 и 0,28 – по массе пар на 69 % спирт.
  say("спирта в ушедшем паре, доля по массе", (lost(4) / (lost(0) + lost(4))).toFixed(3), Math.abs(lost(4) / (lost(0) + lost(4)) - .69) < .07, "0,69 ± 0,07"); say("смесь: пропало, мг", [0, 4].map(k => ((t[k] - z[k]) * 1e6).toFixed(0)).join(" и "), [0, 4].every(k => Math.abs(t[k] - z[k]) < 5e-5), "± 50"); say("смесь, м/с", v.max.toFixed(1), v.max < 5, "< 5");
});
await check("лабиринт", async () => {
  set("pull", "Земля"); b.open("maze"); b.stop(); await b.run(1500); const f = await b.read("flow"); let big = 0, all = 0; for (let i = 3; i < f.length; i += 4) { all += f[i]; if (f[i] > 2) big += f[i]; } const v = await look();
  say("частиц", v.n, v.n === 15000, "15000"); say("сжато, доля", (big / all).toFixed(3), big / all < .06, "< 0,06");
  const p = await b.read(), s = b.scene(); let tray = 0; for (let i = 0; i < p.length; i += 4) if (p[i] > 33 * s.size) tray++; say("дошло до лотка", tray, tray > 3000, "> 3000");
});
await check("время", async () => { b.build(b.wave(120000)); const t = performance.now(); await b.run(300); const ms = (performance.now() - t) / 300; b.build(b.pot(b.SUBSTANCES[0], 1, 371.5, 80000, "open")); await b.run(60); const u = performance.now(); await b.run(300); say("волна и кипение, мс на кадр", ms.toFixed(1) + " " + ((performance.now() - u) / 300).toFixed(1), true, "смотреть"); });
return { out };
