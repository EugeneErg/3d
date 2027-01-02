// Проверки ядра на видеокарте. Запуск: node scripts/gpu.mjs dist/engine.html engine/tests/world.js итог
// Каждая: имя, что намерено, предел. Пределы – с запасом от ответа, который известен, а не от того, что вышло.
b.stop(); await new Promise(r => setTimeout(r, 300));
const out = [], only = globalThis.ONLY, say = (name, value, ok, need) => out.push(`${ok ? "ok  " : "BAD "} ${name}: ${value} (надо ${need})`);
const set = (id, v) => { const e = document.getElementById(id); e.value = v; e.dispatchEvent(new Event("change")); };
const look = async () => {
  const p = await b.read(), v = await b.read("motion"); let e = 0, h = 0, n = 0, top = 0;
  for (let i = 0; i < p.length / 4; i++) { if (p[i * 4 + 1] < -9) continue; const q = v[i * 12] ** 2 + v[i * 12 + 4] ** 2 + v[i * 12 + 8] ** 2; e += q; h += 9.81 * p[i * 4 + 1]; n++; top = Math.max(top, q); }
  return { rms: 1000 * Math.sqrt(e / n), max: Math.sqrt(top), all: p.length / 4, energy: (e / 2 + h) / n, n };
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
const vessel = (scene, top, dry, pull, what = 0) => { document.getElementById("what").selectedIndex = what; set("pull", pull); set("top", top); set("dry", dry ? "Испаряется" : "Без испарения"); b.open(scene); b.stop(); };
// Мало воды в широком баке: столбик рушится и должен улечься. Полную энергию усредняем за качание: в один миг волна то стоит, то несётся.
await check("мелкая вода", async () => {
  const s = b.calm(60000), h = s.size, f = s.start(), keep = []; let x0 = 1e9, x1 = -1e9, y0 = 1e9; for (let i = 0; i < f.length; i += 6) { x0 = Math.min(x0, f[i]); x1 = Math.max(x1, f[i]); y0 = Math.min(y0, f[i + 1]); }
  for (let i = 0; i < f.length; i += 6) if (f[i] < x0 + (x1 - x0) * .3 && f[i + 1] < y0 + 3.75 * h) keep.push(...f.slice(i, i + 6)); s.start = () => new Float32Array(keep); b.build(s);
  const L = x1 - x0 + h / 2, d = 1.2 * h, step = Math.round(120 * L / Math.sqrt(9.81 * L / Math.PI * Math.tanh(Math.PI * d / L)) / 12), e = [], k = []; let at = 0, left = 0;
  for (const t of [10, 20, 40, 60]) { await b.run(t * 60 - at); at = t * 60; let all = 0, go = 0; for (let j = 0; j < 12; j++) { const p = await b.read(); await b.run(1); const q = await b.read(); await b.run(step - 1); at += step; let u = 0, y = 0, n = 0; for (let i = 0; i < p.length; i += 4) if (p[i + 1] > -9 && q[i + 1] > -9) { u += [0, 1, 2].reduce((a, c) => a + (q[i + c] - p[i + c]) ** 2, 0) * 1800; y += p[i + 1]; n++; } go += u / n / 12; all += (u + 9.81 * y) / n / 12; left = n; } e.push(all); k.push(Math.sqrt(2 * go) * 1e3); }
  say("слой 5 см: едет через 10, 20, 40, 60 с, мм/с", k.map(v => v.toFixed(0)).join(" "), k[3] < 40 && k[1] < k[0] && k[2] < k[1] && k[3] < k[2], "< 40 и только тише"); say("энергия после 20 с, мДж/кг", e.slice(1).map(v => ((v - e[1]) * 1e3).toFixed(1)).join(" "), e[3] <= e[1] + 1e-3, "не растёт"); say("частиц осталось", left, left === keep.length / 6, String(keep.length / 6));
});
await check("тонкий слой", async () => {
  // Слой тоньше клетки: налили на сухое дно и ждём. Должен разойтись по всему дну и заснуть. Накрыта та клетка, где лежит хоть часть частицы: одна частица – это четыре соседние клетки.
  for (const [tool, frames, cover] of [[0, 48, .8], [0, 240, .99]]) {
    b.open("fill"); b.stop(); const s = b.scene(), h = s.size, floor = .5 * .35 / h / h, side = [0, 2].map(c => (s.cells[c] - Math.round((c ? .35 : .5) / h)) / 2), inner = (x, z) => x >= side[0] && z >= side[1] && x < s.cells[0] - side[0] && z < s.cells[2] - side[1]; b.use(tool, [s.cells[0] * h * .35, h * 2, s.cells[2] * h * .5]); await b.run(frames); b.drop(); await b.run(1800);
    const p = await b.read(); await b.run(1); const q = await b.read(), wet = new Set(); let u = 0, n = 0; for (let i = 0; i < p.length; i += 4) if (p[i + 1] > -9 && q[i + 1] > -9) { u += [0, 1, 2].reduce((a, c) => a + (q[i + c] - p[i + c]) ** 2, 0) * 3600; for (let k = 0; k < 4; k++) { const x = Math.floor(p[i] / h - .5) + (k & 1), z = Math.floor(p[i + 2] / h - .5) + (k >> 1); if (inner(x, z)) wet.add(x + "," + z); } n++; }
    const mm = n / 8 * h / floor * 1e3, v = Math.sqrt(u / n) * 1e3; say(`слой ${mm.toFixed(1)} мм через 30 с: едет, мм/с`, v.toFixed(1), v < 3, "< 3"); say("накрыто дна, доля", (wet.size / floor).toFixed(2), wet.size / floor > cover, `> ${cover}`); }
});
await check("горстка капель", async () => {
  // Две сотни частиц на всё дно: каждая – лужица, которую держит край. Автор увидел, что они не засыпают.
  b.open("fill"); b.stop(); const s = b.scene(), h = s.size; b.use(0, [s.cells[0] * h * .35, h * 2, s.cells[2] * h * .5]); await b.run(8); b.drop(); await b.run(1800);
  const p = await b.read(); await b.run(60); const q = await b.read(), far = []; for (let i = 0; i < p.length; i += 4) if (p[i + 1] > -9 && q[i + 1] > -9) far.push(Math.hypot(q[i] - p[i], q[i + 2] - p[i + 2]) * 1e3); far.sort((x, y) => x - y);
  say("через 30 с сдвиг за секунду, мм: обычный и у 95 %", `${far[far.length >> 1].toFixed(3)} и ${far[Math.floor(far.length * .95)].toFixed(2)}`, far[far.length >> 1] < .05 && far[Math.floor(far.length * .95)] < 1, "< 0,05 и < 1"); say("частиц", far.length, far.length > 150, "> 150");
});
await check("струя", async () => {
  // Носик радиусом 10 мм. Сначала – когда первая капля долетает до дна: цепочка в docs/models/drip.py, шаг в четверть нашего. Потом радиус на разной высоте, в среднем за секунду: точное решение уравнения Эггерса и Дюпона (docs/models/strand.py, rad).
  for (const [tool, lands, need] of [[0, .174, [[.08, 8.3], [.15, 7.55]]], [1, .354, [[.03, 4.19], [.08, 3.07], [.15, 2.56]]], [2, 1.23, [[.03, 2.5], [.08, 1.38], [.15, 1.02]]]]) {
    b.open("fill"); b.stop(); const s = b.scene(), h = s.size, top = s.reach.high[1] - h, name = s.tools[tool].title; b.use(tool, [s.cells[0] * h * .5, h * 2, s.cells[2] * h * .5]);
    const flies = async () => { const q = await b.read(), m = await b.read("motion"), x = await b.read("mixes"), all = []; for (let i = 0; i < q.length / 4; i++) if (x[i * 12 + 9] > 0 && m[i * 12 + 7] >= 0) all.push([top - q[i * 4 + 1], m[i * 12 + 6] * 1e3]); return all.sort((a, c) => a[0] - c[0]); };
    let t = Math.floor(lands * 60 * .8); await b.run(t); for (; t < 120; t++) { await b.run(1); const x = await b.read("mixes"); let down = false; for (let i = 9; i < b.kin() * 12; i += 12) down ||= x[i] === 0; if (down) break; } const deep = top - s.reach.low[1];
    say(`${name}: капля долетела, с`, (t / 60).toFixed(2), Math.abs(t / 60 / lands / Math.sqrt(deep / .35) - 1) < .12, `${(lands * Math.sqrt(deep / .35)).toFixed(2)} ± 12 %`);
    await b.run(120); const got = need.map(() => 0); for (let k = 0; k < 20; k++) { await b.run(3); const all = await flies(); need.forEach(([z], n) => { const k = Math.max(1, all.findIndex(a => a[0] >= z)), [a, c] = [all[k - 1], all[k]]; got[n] += (a[1] + (c[1] - a[1]) * (z - a[0]) / (c[0] - a[0])) / 20; }); }
    say(`${name}: радиус, мм, на ${need.map(([z]) => z * 100).join(", ")} см`, got.map(r => r.toFixed(2)).join(" "), got.every((r, k) => Math.abs(r / need[k][1] - 1) < .05), need.map(([, r]) => r).join(" ") + " ± 5 %");
    b.drop(); await b.run(300); say(`${name}: кран закрыт пять секунд, в воздухе частиц`, (await flies()).length, (await flies()).length <= 1, "нить оборвалась: 0 или одна капля на носике");
  }
});
await check("горка", async () => {
  // Мёд льётся нитью на сухое дно сорок секунд. Высота по кольцам шириной в клетку – решение уравнения Хапперта для круглой лужи с постоянным притоком (docs/models/mound.py). И ни в одном столбике мёд не сжат: сетка этого не видит.
  b.open("fill"); b.stop(); const s = b.scene(), h = s.size, at = [s.cells[0] * h * .5, h * 2, s.cells[2] * h * .5]; b.use(2, at); await b.run(2400); const p = await b.read(), x = await b.read("mixes"), ring = Array(5).fill(0), cols = {}, tops = {};
  for (let i = 0; i < p.length / 4; i++) { if (p[i * 4 + 1] < -9 || x[i * 12 + 9] > 0) continue; const r = Math.hypot(p[i * 4] - at[0], p[i * 4 + 2] - at[2]) / h; if (r < 5) ring[Math.floor(r)]++; const k = Math.floor(p[i * 4] / h) + "," + Math.floor(p[i * 4 + 2] / h); cols[k] = (cols[k] ?? 0) + 1; }
  const deep = ring.map((n, r) => n / 8 / (Math.PI * (2 * r + 1)) * h * 1e3), need = [11.9, 10.1, 9, 8, 7]; say("мёд: высота горки по кольцам, мм", deep.map(v => v.toFixed(1)).join(" "), deep.every((v, r) => Math.abs(v / need[r] - 1) < (r ? .25 : .5)), need.join(" ") + " ± 25 %, под нитью ± 50 %: там четыре столбика"); const most = Math.max(...Object.values(cols)) / 8; say("самый набитый столбик, клеток", most.toFixed(2), most < 2, "< 2: было 2,75");
});
await check("через край", async () => {
  // С полки густое стекает нитями, и стоят они не чаще половины волны Рэлея и Тейлора: у глицерина 20 мм, у мёда 17,8 (λ = 2π√(2σ/ρg)). Ничего не пропадает, и на полке не копится.
  for (const [tool, wave, time] of [[0, 17.8, 60], [2, 20, 10]]) {
    b.open("shelf"); b.stop(); const s = b.scene(), h = s.size, e = s.reach.low, at = [e[0] + .14, h * 2, e[2] + .125], top = e[1] + .1875, name = s.tools[tool].title; b.use(tool, at); await b.run(time * 60); const on = []; const gaps = []; let both = 0;
    for (let k = 0; k < 20; k++) {
      await b.run(6); const p = await b.read(), x = await b.read("mixes"), m = await b.read("motion"), z = []; let n = 0; for (let i = 0; i < p.length / 4; i++) { if (p[i * 4] < e[0] + .19) { if (p[i * 4 + 1] > top - .001 && !(x[i * 12 + 9] > 0)) n++; continue; } if (x[i * 12 + 9] > 0) { const y = p[i * 4 + 1] - top, d = m[i * 12 + 5], up = m[i * 12 + 7]; if (y + up > -.05 && y - Math.max(d, 0) < -.05) z.push((p[i * 4 + 2] - m[i * 12 + 3 - 0]) * 1e3); } }
      on.push(n); if (z.length) both++; z.sort((a, c) => a - c); if (z.length > 1) gaps.push((z[z.length - 1] - z[0]) / (z.length - 1));
    }
    say(`${name}: на пяти сантиметрах ниже полки нить есть, доля времени`, (both / 20).toFixed(2), both >= 18, "от 0,9: струя, а не крупинки"); const gap = gaps.reduce((a, g) => a + g, 0) / Math.max(gaps.length, 1); say(`${name}: между нитями в среднем, мм`, gaps.length ? gap.toFixed(0) : "одна нить", !gaps.length || gap > wave / 2, `от ${(wave / 2).toFixed(0)}: чаще половины волны капли не встают`);
    const l = await b.health(); say(`${name}: пропало частиц`, l.gone + l.bad, l.gone + l.bad === 0, "0");
  }
});
await check("слой не дрожит", async () => {
  // Нет лишней энергии – частица только доползает, а не топчется: путь за полсекунды равен сдвигу. С подкачкой путь был впятеро длиннее.
  b.open("fill"); b.stop(); const s = b.scene(), h = s.size; b.use(0, [s.cells[0] * h * .35, h * 2, s.cells[2] * h * .5]); await b.run(48); b.drop(); await b.run(2400);
  const P = [await b.read()]; for (let k = 0; k < 30; k++) { await b.run(1); P.push(await b.read()); } const net = [], path = []; let all = [0, 0];
  for (let i = 0; i < P[0].length; i += 4) { if (P[0][i + 1] < -9 || P[30][i + 1] < -9) continue; const d = (a, c) => Math.hypot(...[0, 1, 2].map(k => a[i + k] - c[i + k])) * 2e3, n = d(P[30], P[0]); let w = 0; for (let k = 0; k < 30; k++) w += d(P[k + 1], P[k]); net.push(n); path.push(w); all[0] += n; all[1] += w; }
  const mid = v => v.sort((x, y) => x - y)[v.length >> 1]; say("путь к сдвигу", (all[1] / all[0]).toFixed(2), all[1] / all[0] < 1.3, "1: не топчется"); say("обычная скорость через 40 с, мм/с", mid(path).toFixed(3), mid(path) < .03, "< 0,03 и убывает до нуля");
});
await check("крышка", async () => {
  vessel("void", "Холодная крышка", 0, "Земля"); await b.run(300); const a = await look(); say("пустота, не испаряется, мм/с", a.rms.toFixed(2), a.rms < 0.5, "< 0,5");
  const m = b.scene().cells.map(c => c * b.scene().size / 2); await swipe(t => [m[0] - .13 + t * .26, .1, m[2]], [1.2, 0, 0], .04); const still = []; for (const t of [40, 80, 120]) { await b.run(t * 60 - still.length * 2400 - (still.length ? 84 : 0)); let q = 0; for (let k = 0; k < 12; k++) { await b.run(7); q += (await look()).rms ** 2 / 12; } still.push(Math.sqrt(q)); } say("через 40, 80 и 120 с после пальца, мм/с", still.map(v => v.toFixed(0)).join(" "), still[1] < still[0] / 2 && still[2] < 5, "каждые 40 с вдвое тише, под конец < 5");
  vessel("void", "Холодная крышка", 1, "Земля"); await b.run(1500); const e = await look(), g = (await b.audit()).homes[1][0] * 1e3; say("испаряется под крышкой, мм/с", e.rms.toFixed(1), e.rms < 15, "< 15"); say("пара под крышкой, г", g.toFixed(3), g > .13 && g < .35, "около 0,25: насыщение при 20 °C");
});
await check("вакуум", async () => {
  vessel("void", "Сетка сверху", 1, "Земля"); const f = await b.audit(), m0 = f.homes[0][0], z = total(f); let q, worst = 0;
  // Одну каплю пар разгоняет как придётся, до 23 м/с: смотрим часто и берём двадцатую по скорости.
  for (let k = 0; k < 108; k++) { await b.run(10); const p = await b.read(), v = []; for (let i = 0; i < p.length; i += 4) if (p[i + 1] > -9) v.push(p[i + 3]); worst = Math.max(worst, v.sort((a, c) => c - a)[19]); } q = await b.audit();
  const kg = q.homes[0][0], t = (q.homes[0][8] / kg - 334e3) / 4186, need = m0 * 4186 * (20 - t) / 2.48e6, lost = m0 - kg;
  say("вакуум остудил до, °C", t.toFixed(1), t < 12, "< 12"); say("испарилось на джоуль против формулы", (lost / need).toFixed(3), Math.abs(lost / need - 1) < .08, "1 ± 0,08"); say("двадцатая по скорости капля, м/с", worst.toFixed(1), worst < 12, "< 12"); say("пропало воды, мг", ((total(q)[0] - z[0]) * 1e6).toFixed(0), Math.abs(total(q)[0] - z[0]) < 5e-5, "± 50");
});
await check("к центру", async () => {
  for (const top of ["Холодная крышка", "Верх открыт"]) { vessel("pot", top, "1", "К центру"); const f = total(await b.audit()); let worst = 0; for (let k = 0; k < 4; k++) { await b.run(90); worst = Math.max(worst, (await look()).max); } const g = total(await b.audit()); say(`${top}, м/с`, worst.toFixed(1), worst < 4, "< 4"); say(`${top}, пропало, мг`, ((g[0] - f[0]) * 1e6).toFixed(0), Math.abs(g[0] - f[0]) < 5e-5, "± 50"); }
});
await check("кипение", async () => {
  for (const w of ["Вода", "Спирт", "Ртуть", "Выдуманное"].map(n => b.SUBSTANCES.findIndex(s => s.name === n))) { b.build(b.pot(b.SUBSTANCES[w], 1, b.SUBSTANCES[w].boils - 1.5, 80000, "open")); const f = await b.audit(), t0 = total(f); await b.run(600); const a = await b.audit(), t = total(a), v = await look(), kg = f.homes[0][0];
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
  // Лоток сверху открыт: через край капле выплеснуться можно, пропасть без следа – нет.
  // Выплеск – случай: тот же ход, если сдвинуть струю на сотую клетки, даёт то ноль, то два десятка. Поэтому среднее по четырём струям.
  const p = await b.read(), spilt = [v.all - v.n]; say("сжато, доля", (big / all).toFixed(3), big / all < .06, "< 0,06");
  const s = b.scene(); let tray = 0; for (let i = 0; i < p.length; i += 4) if (p[i] > 33 * s.size) tray++; say("дошло до лотка", tray, tray > 3000, "> 3000");
  for (let k = 1; k < 4; k++) {
    b.open("maze"); b.stop(); const s = b.scene(), pour = s.pour; let q = k * 7919 + 1; const near = () => { q = q * 48271 % 2147483647; return (q / 2147483647 - .5) * s.size * .02; };
    s.pour = (f, g) => { const d = pour(f, g); return d && { ...d, drops: Float32Array.from(d.drops, (v, i) => i % 6 < 3 ? v + near() : v) }; }; b.build(s); await b.run(1500); const l = await look(); spilt.push(l.all - l.n);
  }
  say("частиц налито и выплеснулось в четырёх прогонах", `${v.all} и ${spilt.join(" ")}`, v.all === 15000 && spilt.reduce((a, n) => a + n / 4, 0) < 15, "15000, в среднем выплеснулось < 0,1 %");
});
// Как далеко ушёл край налитого от ближней стенки, м. Хвост в тысячную долю частиц – брызги.
const edge = async h => { const p = await b.read(), x = []; for (let i = 0; i < p.length; i += 4) if (p[i + 1] > -9) x.push(p[i] - h); x.sort((a, c) => a - c); return x[Math.floor(x.length * .999)] + h / 4; };
await check("растекание", async () => {
  // Столб воды рушится. Скорость края в шести опытах – от 1,14 до 1,74 √(gH) (arXiv 1308.0115, таблица 1).
  const s = b.dam(60000), H = .8, c = Math.sqrt(9.81 * H); b.build(s); await b.run(17); const x = await edge(s.size); await b.run(8); const v = (await edge(s.size) - x) / (8 / 60) / c;
  say("столб воды: скорость края, √(gH)", v.toFixed(2), v > 1.14 && v < 1.74, "1,14–1,74");
  // Густое: край идёт как 1,411 (g A³ t / 3ν)^⅕ (Хапперт, 1982). Столбик помнит себя тем дольше, чем он гуще: мёд сверяем через две секунды, глицерин через одну.
  for (const [n, nu, t] of [["HONEY", 14.3 / 1420, 2], ["GLYCERIN", 1.41 / 1261, 1]]) { const s = b.spread([b.STUFFS[n]]); b.build(s); await b.run(60 * t); const x = await edge(s.size) / (1.411 * (9.81 * .0024 ** 3 * t / (3 * nu)) ** .2); say(`${b.STUFFS[n].name}: край через ${t} с, доля от формулы`, x.toFixed(2), Math.abs(x - 1) < .15, "1 ± 0,15"); }
});
// Точный ответ для плиты и слоя над ней: то же уравнение тепла, но в одной черте и в сорок раз мельче.
const layer = (s, cold, warm, deep, time) => {
  const M = 125, B = 50, dx = .001, dt = .25 * dx * dx / (237 / 2700 / 900), e = new Float64Array(M), base = new Float64Array(B).fill(cold), T = new Float64Array(M), n = Math.round(deep / dx), rho = s.density;
  const heat = t => t > s.melts ? s.fusion + s.heatLiquid * (t - s.melts) : s.heatSolid * (t - s.melts); e.fill(heat(warm));
  for (let t = 0; t < time; t += dt) {
    for (let i = 0; i < n; i++) T[i] = e[i] < 0 ? s.melts + e[i] / s.heatSolid : e[i] > s.fusion ? s.melts + (e[i] - s.fusion) / s.heatLiquid : s.melts;
    const k = i => { const f = Math.min(1, Math.max(0, 1 - e[i] / s.fusion)); return s.conductsSolid * f + s.conducts * (1 - f); }; const q = 2 * (T[0] - base[B - 1]) / (dx / k(0) + dx / 237); let below = q;
    for (let i = 0; i < n; i++) { const up = i + 1 < n ? 2 * (T[i + 1] - T[i]) / (dx / k(i) + dx / k(i + 1)) : 0; e[i] += (up - below) * dt / (rho * dx); below = up; }
    let low = 0; for (let i = 0; i < B; i++) { const up = i + 1 < B ? 237 * (base[i + 1] - base[i]) / dx : q; base[i] += (up - low) * dt / (2700 * 900 * dx); low = up; }
  }
  return e.slice(0, n).reduce((a, h) => a + (heat(warm) - h) * rho * dx, 0);
};
// Ледяные бруски 4 × 3 × 4 см в пустом холодном сосуде: где стоят середины, клеток от угла сетки, и как летят.
const H = [.02, .015, .02];
const place = (spots, down) => {
  const s = b.forge(b.SUBSTANCES[0], "drop"), h = s.size; s.warmth = s.outsideWarmth = 190; s.heats.fill(190); s.outside = 0; s.gravity = [0, -down, 0]; s.falls = () => null; s.start = () => new Float32Array(0); s.puts = [];
  s.yard.things = spots.map(({ at, speed = [0, 0, 0] }) => ({ kind: 0, half: H, at: at.map(v => v * h), speed, warmth: 190 })); b.build(s); return { h, c: s.cells[0] / 2, low: s.reach.low[1] / h };
};
const pace = q => Math.max(...q.map(o => Math.hypot(...o.speed))) * 1e3;
await check("кусок", async () => {
  const { h, c, low } = place([{ at: [14, 12, 14] }], 9.81); await b.run(5); let [q] = await b.things(); say("падает, м/с через 5 кадров", q.speed[1].toFixed(3), Math.abs(q.speed[1] + 9.81 * 5 / 60) < .01, "-0,818 ± 0,01");
  await b.run(115); [q] = await b.things(); say("лежит: скорость, мм/с, и высота середины, мм", `${pace([q]).toFixed(2)} ${((q.at[1] - low * h) * 1e3).toFixed(1)}`, pace([q]) < 1 && Math.abs(q.at[1] - low * h - H[1]) < .0005, "< 1 и 15,0 ± 0,5");
  // Лёд скользит по стеклянному дну: из двух трений работает меньшее, льда, 0,1; путь v²/(2µg).
  const mu = .1; place([{ at: [c, low + 3.02, c], speed: [.2, 0, 0] }], 9.81); await b.run(60); [q] = await b.things(); const way = .2 ** 2 / (2 * mu * 9.81), gone = q.at[0] - c * h;
  say("проскользил до остановки, мм", (gone * 1e3).toFixed(1), Math.abs(gone - way) < .004 && pace([q]) < 3, `${(way * 1e3).toFixed(1)} ± 4`); await b.run(600); const [k] = await b.things(), off = Math.hypot(k.at[0] - q.at[0], k.at[2] - q.at[2]) * 1e3; say("стоит: уполз за 10 с, мм", off.toFixed(2), off < 1, "< 1");
});
await check("шар на полу", async () => {
  // Шар стоит на высоте своего радиуса и не входит в стекло.
  b.open("ice"); b.stop(); const s = b.scene(), { low, high } = s.reach, k = s.tools.findIndex(t => t.kind === "throw"), R = s.tools[k].radius, n = (await b.things()).length; b.use(k, [s.cells[0] * s.size * .75, low[1] + R, high[2] - R]); await b.run(240);
  const all = (await b.things()).filter(q => s.kinds[q.kind].name === "Сталь"), c = all[0]?.at ?? [0, 0, 0], sunk = [c[1] - low[1], high[2] - c[2]].map(d => (R - d) * 1e3);
  say("утоплен в пол и в стекло, мм", sunk.map(d => d.toFixed(1)).join(" "), all.length === 1 && Math.abs(sunk[0]) < .1 * s.size * 1e3 && sunk[1] < .1 * s.size * 1e3, "< 3,6: десятая клетки");
});
await check("два куска", async () => {
  let { h, c } = place([{ at: [14, 5, 14] }, { at: [15, 12, 15] }], 9.81); const see = () => b.things(); await b.run(300); let q = await see();
  say("стопка: между серединами, клеток, и тел", `${((q[1].at[1] - q[0].at[1]) / h).toFixed(2)} ${q.length}`, q.length === 2 && Math.abs(Math.abs(q[1].at[1] - q[0].at[1]) / h - 6) < .15, "6 ± 0,15 и 2"); say("стопка: скорость, мм/с", pace(q).toFixed(2), pace(q) < 3, "< 3");
  const was = q.map(o => o.at); await b.run(600); q = await see(); const off = Math.max(...q.map((o, i) => Math.hypot(o.at[0] - was[i][0], o.at[2] - was[i][2]))) * 1e3; say("стопка: уползла за 10 с, мм", off.toFixed(2), off < 1, "< 1");
  place([{ at: [c - 5, 5, c] }, { at: [c + .5, 12, c] }], 9.81); await b.run(300); q = await see(); const up = (Math.max(...q.map(o => o.at[1])) - Math.min(...q.map(o => o.at[1]))) / h; say("висит краем – свалился: высота над нижним, клеток", up.toFixed(2), up < 4.5, "< 4,5");
  place([{ at: [c - 5, 12, c], speed: [.3, 0, 0] }, { at: [c + 5, 12, c], speed: [-.1, 0, 0] }], 0); await b.run(5); q = await see(); const sum = q.reduce((n, o) => n + o.speed[0], 0) / 2; say("столкнулись в пустоте: средняя скорость, мм/с", (sum * 1e3).toFixed(1), q.length === 2 && Math.abs(sum - .1) < .003, "100 ± 3: импульс тот же");
});
// Чужое твёрдое в воде: тяжёлое тонет, лёгкое всплывает. Разгон – (r − 1) / (r + C) от тяжести, где C – вода, которую кусок тащит с собой. Для этого кубика в этом сосуде C = 0,96: посчитано отдельно, потоком без вязкости на сетке вчетверо мельче.
// Тела-формы в воде: осадка по Архимеду, лежат на дне, сами никуда не едут.
await check("берег", async () => {
  const lone = async (packs, seconds) => {
    b.open("float"); b.stop(); const s = b.scene(), h = s.size, k = s.kinds.findIndex(m => m.name === "Сосна"), [plank] = s.yard.things, half = .05;
    s.kinds = s.kinds.map((m, i) => i === k ? { ...m, packs } : m); s.yard = { ...s.yard, things: [{ ...plank, at: [2 * h + .504, h + .36, 2 * h + .306] }] };
    const c = [2 * h + .504, h + .36, 2 * h + .306], wide = [.14, .05, .08], st = s.start(), keep = []; for (let i = 0; i < st.length; i += 6) if (!wide.every((v, a) => Math.abs(st[i + a] - c[a]) < v)) keep.push(...st.slice(i, i + 6)); s.start = () => new Float32Array(keep); b.build(s); await b.run(seconds * 60);
    let y = 0, side = 0; for (let i = 0; i < 40; i++) { await b.run(15); const q = (await b.things())[0]; y += (q.at[1] - h) / 40; side += (q.speed[0] ** 2 + q.speed[2] ** 2) / 40; }
    const p = await b.read(), m = await b.read("mixes"); let n = 0; for (let i = 0; i < p.length / 4; i++) if (p[i * 4 + 1] > -9 && !(m[i * 12 + 10] > 0)) n++;
    const room = 28 * 17 * h * h, body = .28 * .1 * .16; return { sunk: (n * (h / 2) ** 3 / room - y + half) / (2 * half - body / room), side: Math.sqrt(side) * 1e3, y, n };
  };
  for (const r of [.35, .5, .7]) { const q = await lone(r * 998, 40); say(`доска плотности ${r}: погружено, доля`, q.sunk.toFixed(3), Math.abs(q.sunk - r) < .02, `${r} ± 0,02`); say("сама поехала вбок, мм/с", q.side.toFixed(0), q.side < 20, "< 20: за 40 с всё успокоилось"); }
  b.open("float"); b.stop(); await b.run(600); const rest = await b.things(), h = b.scene().size, low = rest.filter(q => q.at[1] < .15), y = low.map(q => ((q.at[1] - h) * 1e3).toFixed(1)).join(" ");
  say("стекло и гранит лежат на дне: середины, мм", y, low.length === 2 && Math.abs(low[0].at[1] - h - .03) < .001 && Math.abs(low[1].at[1] - h - .08) < .001, "30 и 80 ± 1"); say("и стоят, мм/с", Math.max(...low.map(q => Math.hypot(...q.speed) * 1e3)).toFixed(2), low.every(q => Math.hypot(...q.speed) < 2e-3), "< 2");
  // Быстрый стальной шар в стекло под водой: ничего не пропало и не взорвалось.
  const s = b.scene(); for (let k = 0; k < 6; k++) { b.use(0, [.4 + .05 * k, .1, .35]); await b.run(40); } await b.run(200); const v = await look(), all = await b.things(), at = Math.max(...all.map(q => Math.hypot(...q.speed)));
  say("после шести шаров: тел, самое быстрое тело и вода, м/с", `${all.length} ${at.toFixed(2)} ${v.max.toFixed(2)}`, all.length >= 10 && at < 1 && v.max < 3 && all.every(q => q.at.every(Number.isFinite)), "от 10, < 1 и < 3");
});
await check("рецепты", async () => {
  // Каждая сцена из рецепта: ничего не пропало, никто не раскалился сам, вода не прошла сквозь тела и никто не провалился.
  for (const [name, tool] of [["float", 0], ["water", null], ["pool", 0], ["still", 0], ["thaw", null], ["ice", 1], ["rime", 0]]) {
    b.open(name); b.stop(); const z = total(await b.audit()), s = b.scene(), hottest = Math.max(s.warmth, s.outsideWarmth, ...s.yard.things.map(d => d.warmth), ...s.tools.map(t => t.kind === "air" ? 0 : t.warmth)), stood = await b.things();
    if (tool !== null) b.use(tool, s.look); await b.run(600); b.drop();
    const v = await look(), a = total(await b.audit()).map((q, k) => q - z[k]), se = await b.read("seen"), x = await b.read("mixes"), p = await b.read(), all = await b.things(), ok = await b.health(); let top = 0; for (let i = 0; i < se.length; i += 4) top = Math.max(top, se[i]);
    say(`${s.name}: пропало, г и кДж`, `${(a[0] * 1e3).toFixed(2)} ${(a[8] / 1e3).toFixed(2)}`, Math.abs(a[0]) < 5e-3 && Math.abs(a[8]) < 2e3, "± 5 и ± 2");
    say(`${s.name}: горячее всего, К, и самое быстрое, м/с`, `${top.toFixed(0)} ${v.max.toFixed(1)}`, top < hottest + 15 && v.max < 6, `< ${hottest + 15} и < 6`);
    say(`${s.name}: ниже пола тел и частиц`, `${all.filter(q => q.at[1] < s.reach.low[1]).length} ${ok.gone}`, all.every(q => q.at[1] > s.reach.low[1]) && ok.bad === 0, "0");
    if (name === "rime") { const up = (all.find(q => s.kinds[q.kind].name === "Сталь").at[1] - s.reach.low[1] - .0375) * 1e3; say("Наледь: плита приподнялась, мм", up.toFixed(2), Math.abs(up) < .5, "< 0,5: сталь в воде лежит на дне"); }
    if (name === "ice") {
      const slab = all.filter(q => s.kinds[q.kind].name === "Вода").sort((a, b) => b.mass - a.mass)[0], low = slab.at[1] - .06; let through = 0, more = 0; for (let i = 0; i < p.length / 4; i++) if (x[i * 12] > 0 && !(x[i * 12 + 10] > 0)) { more++; if (p[i * 4 + 1] < low && Math.hypot(p[i * 4] - s.look[0], p[i * 4 + 2] - s.look[2]) < 3 * s.size) through++; }
      say(`${s.name}: прямо под струёй оказалось, доля налитого`, (through / Math.max(more, 1)).toFixed(3), through < .1 * more, "< 0,1: вода стекает с краёв, а не сквозь лёд"); say(`${s.name}: плита стоит на опорах, сдвинулась, мм`, (Math.abs(slab.at[1] - stood[2].at[1]) * 1e3).toFixed(1), Math.abs(slab.at[1] - stood[2].at[1]) < .01, "< 10");
    }
  }
});
await check("плотность", async () => {
  for (const [name, packs] of [["тяжёлое", 11000], ["лёгкое", 300]]) {
    const s = b.forge(b.SUBSTANCES[0], "drop"), h = s.size, r = packs / 998, c = s.cells[0] / 2 * h, at = [c, 7 * h, c], fill = s.start(), rest = [], half = [.02, .015, .02];
    for (let i = 0; i < fill.length; i += 6) if (!half.every((v, a) => Math.abs(fill[i + a] - at[a]) < v)) rest.push(...fill.slice(i, i + 6));
    s.kinds = [...s.kinds, { ...b.SUBSTANCES[0], name, packs, grips: .1, melts: 1000, boils: 3000, volatile: 0 }]; s.pours = [1, 0, 0, 0, 0]; s.thick = [...s.thick, 0]; s.air = [...s.air, 0];
    s.warmth = 293; s.heats.fill(293); s.start = () => new Float32Array(rest); s.falls = () => null; s.yard.things = [{ kind: 4, half, at, warmth: 293 }]; b.build(s);
    await b.run(3); const a = (await b.things())[0].speed[1] * 20 / 9.81, need = (1 - r) / (r + .96); say(`${name}: разгон в воде, доля тяжести`, a.toFixed(3), Math.abs(a / need - 1) < .15, `${need.toFixed(3)} ± 15 %`);
    await b.run(900); const [e] = await b.things(), level = h * (1 + (rest.length / 6 + 768 * Math.min(r, 1)) / s.rest / 400), sunk = (level - (e.at[1] - 3 * h)) / (6 * h), v = await look(); for (let k = 1; k < 8; k++) { await b.run(30); v.rms += (await look()).rms; } v.rms /= 8; // качка неровная: среднее за 4 с
    if (r > 1) say(`${name}: лежит на дне, середина, клеток от дна`, (e.at[1] / h - 1).toFixed(2), Math.abs(e.at[1] / h - 4) < .3, "3 ± 0,3"); else say(`${name}: погружено, доля`, sunk.toFixed(3), Math.abs(sunk - r) < .05, `${r.toFixed(3)} ± 0,05`);
    say(`${name}: успокоилось, мм/с, и осталось частиц, доля`, `${v.rms.toFixed(1)} ${(v.n / v.all).toFixed(4)}`, v.rms < 20 && v.n > .999 * v.all, "< 20 и > 0,999");
  }
});
// Кармашек жидкого между бруском и коркой на нём заперт. Давление в нём копилось, корка трескалась, и металл вылетал из формы: когда и насколько – случай, поэтому четыре прогона подряд.
await check("карман", async () => {
  const lead = b.SUBSTANCES.find(q => q.name === "Свинец"), left = [], fast = [];
  for (let k = 0; k < 4; k++) { b.build(b.forge(lead, "dip")); b.stop(); let top = 0; await b.run(180); for (let j = 0; j < 18; j++) { await b.run(15); top = Math.max(top, (await look()).max); } const v = await look(); left.push(v.n / v.all); fast.push(top); }
  say("свинец стынет на бруске, четыре раза: осталось частиц, доля, и самая быстрая, м/с", `${left.map(v => v.toFixed(3)).join(" ")} и ${fast.map(v => v.toFixed(1)).join(" ")}`, Math.min(...left) > .999 && Math.max(...fast) < 1, "> 0,999 и < 1");
});
for (const kind of ["Вода", "Свинец"]) await check(`застывание, ${kind}`, async () => {
  { const s = b.SUBSTANCES.find(q => q.name === kind);
    for (const c of ["melt", "freeze", "dip", "pour", "drop"]) {
      const scene = b.forge(s, c); b.build(scene); const f = await b.audit(), z = total(f); await b.run(c === "freeze" || c === "drop" ? 900 : 450); const a = await b.audit(), t = total(a), v = await look(), name = `${s.name}, ${c}`;
      say(`${name}: осталось частиц, доля, и самая быстрая, м/с`, `${(v.n / v.all).toFixed(4)} ${v.max.toFixed(2)}`, v.max < 2 && v.n > .98 * v.all, "> 0,98 и < 2");
      say(`${name}: пропало, мг и Дж`, `${((t[0] - z[0]) * 1e6).toFixed(0)} ${(t[8] - z[8]).toFixed(1)}`, Math.abs(t[0] - z[0]) < 2e-5 && Math.abs(t[8] - z[8]) < 30, "± 20 и ± 30");
      if (c === "melt") { const p = await b.read(), y = p.reduce((q, w, i) => q + (i % 4 === 1 ? w : 0), 0) / v.n / scene.size; say(`${name}: середина куска, клеток от дна`, (y - 1).toFixed(2), y - 1 < 3.05 && y - 1 > 0.5, "не выше 3: пар его не подбрасывает"); }
      if (c === "dip") {
        const p = await b.read(), k = await b.read("mixes"), from = scene.grip.at[1] - scene.grip.to[1], low = 15 * scene.size - from; let deep = 0, high = 0;
        for (let i = 0; i < p.length / 4; i++) if (k[i * 12 + 10] > 0 && !(k[i * 12 + 3] > 0)) { const y = (p[i * 4 + 1] - low) / scene.size; if (y > 0 && y < 3) deep++; if (y >= 4 && y < 7) high++; }
        say(`${name}: корка вверху бруска против низа`, (high / deep).toFixed(2), deep + high > 50 && high > .5 * deep, "> 0,5");
        const bar = async () => (await b.things()).find(q => scene.kinds[q.kind].name === "Алюминий").at[1], was = await bar(); b.lead([scene.grip.at[0], was + .04, scene.grip.at[2]]); await b.run(60); const now = await bar(); say(`${name}: брусок подняли на 40 мм, поднялся на`, ((now - was) * 1e3).toFixed(1), Math.abs(now - was - .04) < 1e-3, "40 ± 1");
        const iced = (await b.things()).filter(q => scene.kinds[q.kind].name === s.name && Math.abs(q.at[1] - now) < .0325).reduce((n, q) => n + q.mass, 0), all = (await b.things()).filter(q => scene.kinds[q.kind].name === s.name).reduce((n, q) => n + q.mass, 0); say(`${name}: и корка поднялась с ним, доля`, (iced / all).toFixed(2), iced > .5 * all, "> 0,5");
      }
      if (c === "freeze") { const cold = s.melts > 390 ? 293.15 : 100, area = (20 * scene.size) ** 2, need = layer(s, cold, scene.warmth, 12 * scene.size, 15) * area, got = f.homes[0][8] - a.homes[0][8]; say(`${name}: отдано плите за 15 с, кДж`, `${(got / 1e3).toFixed(1)} из ${(need / 1e3).toFixed(1)}`, Math.abs(got / need - 1) < .15, "± 15 %"); }
      if (c === "drop" && s.packs < s.density) {
        // Льдинка качается на ±0,2 клетки: один миг попадал куда угодно. Берём среднее за 6 секунд.
        const h = scene.size; let y = 0, n = 0, p; for (let j = 0; j < 12; j++) { await b.run(30); p = await b.read(); const k = await b.read("mixes"); let o = 0, c_ = 0; for (let i = 0; i < p.length / 4; i++) if (k[i * 12 + 10] > 0) { o += p[i * 4 + 1]; c_++; } y += o / c_ / 12; n += c_ / 12; } y *= n;
        const level = h * (1 + (p.length / 4) / scene.rest / 400 - (1 - s.packs / s.density) * n / scene.rest / 400), out = y / n + 3 * h - level; say(`${name}: торчит из воды, доля`, (out / (6 * h)).toFixed(3), Math.abs(out / (6 * h) - (1 - s.packs / s.density)) < .05, (1 - s.packs / s.density).toFixed(3) + " ± 0,05");
      }
    }
  }
});
// Редкие взрывы видны только в долгом прогоне: пузырёк, который «остыл» до сжижения воздуха, ждёт своего часа минуту.
// Ветер. Без него вода стоит. Плита гонит волну, какую ветер 12 м/с нагнал бы на ста метрах (JONSWAP: 61 мм), и тот же ветер растит её дальше: не сильнее, чем по Донелану (1999), высота за 1,2 м – до 1,7 раза.
await check("ветер", async () => {
  const put = (u, air) => { const s = b.gale(u); if (!air) s.wind = [0, 0, 0]; b.build(s); b.stop(); return s; };
  const waves = async (s, from, to) => { const [lx, , lz] = s.reach.low, h = s.size, n = 144, rows = 5, one = h ** 2 / s.rest / (.25 / rows), all = []; let count = 0;
    for (let f = 0; f < to * 60; f += 3) { await b.run(3); if (f < from * 60) continue; const p = await b.read(), e = new Float32Array(n * rows); count = 0; for (let i = 0; i < p.length; i += 4) { const u = (p[i] - lx) / h - .5, t = Math.min(Math.max((p[i + 2] - lz) / .25 * rows - .5, 0), rows - 1), x = Math.floor(u), z = Math.min(Math.floor(t), rows - 2); if (p[i + 1] < -9 || x < 0 || x >= n - 1) continue; count++;
        // частицу делим между соседними столбиками: целиком она перескакивала бы из одного в другой вместе со всем своим рядом, и тихая вода казалась бы волной
        for (const [a, wa] of [[x, 1 - u + x], [x + 1, u - x]]) for (const [c, wc] of [[z, 1 - t + z], [z + 1, t - z]]) e[a + n * c] += one * wa * wc; } all.push(e); }
    return { count, high: x => { const k = Math.round(x / h); let v = 0; for (let q = k - 2; q < k + 3; q++) for (let z = 0; z < rows; z++) { let m = 0, d = 0; for (const e of all) m += e[q + n * z]; m /= all.length; for (const e of all) d += (e[q + n * z] - m) ** 2; v += d / all.length / (5 * rows); } return 4e3 * Math.sqrt(v); } }; };
  // Штиль. Частицы насыпаны случайно и первые секунды укладываются, от этого рябь в доли частицы (она 12,5 мм). Дальше энергии взяться неоткуда: вода обязана затихать.
  const pond = put(0, 1), mean = q => [.8, 1.5, 2, 2.4].reduce((a, x) => a + q.high(x) / 4, 0), fresh = mean(await waves(pond, 1, 4)); await b.run(540); const late = mean(await waves(pond, 0, 3));
  say("штиль: рябь на 1–4 с и на 13–16 с, мм", `${fresh.toFixed(1)} ${late.toFixed(1)}`, late < .6 * fresh && late < 3, "затихает, под конец < 3: четверть частицы");
  const s = put(12, 1), full = b.count ?? (await b.read()).length / 4, blown = await waves(s, 5, 20), bare = await waves(put(12, 0), 5, 20), near = bare.high(.8), grown = blown.high(2) / blown.high(.8), left = bare.high(2) / near;
  say("волна от плиты без ветра, мм", near.toFixed(0), Math.abs(near / 61 - 1) < .2, "61 ± 20 %"); say("на метр двадцать дальше, без ветра и с ветром, раз", `${left.toFixed(2)} ${grown.toFixed(2)}`, left < 1.05 && grown > left + .1 && grown < 1.7, "без ветра не растёт, с ветром от +0,1 до 1,7");
});
// Сыпучее. Слой на наклоне трогается ровно при угле трения и едет с g(sin − μcos); столб шариков обваливается, как в опыте; куча стоит; часы сыплют ровно.
await check("сыпучее", async () => {
  const { SAND } = b.STUFFS, low = () => b.scene().reach.low, put = s => { b.build(s); b.stop(); };
  // Закон кучи сверяют без страницы: engine/solid/tests/dune.cpp. Здесь – что сцена доносит его целым.
  put(b.heap(SAND)); { const way = b.way(), was = way.heaped.volume, [x, y, z] = b.scene().reach.high.map((v, a) => (v + low()[a]) / 2); let n = 0; while (n < 300 && (!n || way.heaped.sliding)) { await b.run(1); n++; } say("куча встала за, с", (n / 60).toFixed(1), n < 120, "< 2");
    const edition = way.edition; await b.run(60); say("и больше не считается и не рисуется заново", way.edition - edition, way.edition === edition, "0"); b.use(1, [x + .1, low()[1] + .05, z]); await b.run(240); const [ball] = await b.things(), v = Math.hypot(...ball.speed), over = ball.at[1] - way.height(ball.at[0], ball.at[2]);
    say("шар в куче лежит, мм/с", (v * 1e3).toFixed(1), v < .002, "< 2"); say("и виден: середина над песком, радиусов", (over / .04).toFixed(2), over > -.04 && over < .06, "от –1 до 1,5"); say("песка столько же, миллионных", ((way.heaped.volume / was - 1) * 1e6).toFixed(0), Math.abs(way.heaped.volume / was - 1) < 2e-5, "< 20"); }
  put(b.glass(SAND)); { const way = b.way(), all = way.heaped.volume, lose = async n => { const was = way.heaped.above; await b.run(n); return (was - way.heaped.above) * 1e6 / n * 60; }; await b.run(30); const one = await lose(60); await b.run(120); const two = await lose(60); say("часы: мл в секунду, первая и четвёртая", `${one.toFixed(0)} ${two.toFixed(0)}`, Math.abs(one / two - 1) < .02, "одинаково"); say("часы: песка столько же, миллионных", ((way.heaped.volume / all - 1) * 1e6).toFixed(0), Math.abs(way.heaped.volume / all - 1) < 2e-5, "< 20"); }
});
// То, что несёт воздух. Сцена «Дым, пар и пыль», но источники свои.
await check("воздух", async () => {
  const s = () => { const q = b.airs(); q.breathes = () => []; return q; }, KG = 36, put = q => { b.build(q); b.stop(); }, nth = name => b.scene().kinds.findIndex(k => k.name === name);
  const held = async k => { const { cells, size } = b.scene(), d = await b.read("store"), m = cells.map(c => c + 1); let air = 0, lies = 0, high = 0; for (let i = 0; i < m[0] * m[1] * m[2] - 1; i++) { const g = d[i * KG + 24 + k]; air += g; lies += d[i * KG + 12 + k]; high += g * (Math.floor(i / m[0]) % m[1] + .5) * size; } return { air, lies, high: high / Math.max(air, 1e-30) }; };
  const force = async () => { const d = await b.read("wind"); let e = 0; for (let i = 0; i < d.length; i += 4) e += d[i] ** 2 + d[i + 1] ** 2 + d[i + 2] ** 2; return e; };
  const puff = (name, grams, frames, up, warmth = 293) => { const q = s(), low = q.reach.low; let n = 0; q.breathes = () => n++ < frames ? [{ at: [low[0] + .25, low[1] + .4, low[2] + .25], radius: .03, speed: [0, up, 0], warmth, made: q.kinds.findIndex(k => k.name === name), rate: grams / 1000 }] : []; put(q); return nth(name); };
  for (const [name, grams] of [["Мука", 6], ["Мелкий песок", 60], ["Дым", .02]]) { const k = puff(name, grams, 20, .8); await b.run(300); const h = await held(k), need = grams / 1000 * 20 / 60; say(`${name}: в воздухе и на стенках к тому, что пустили`, ((h.air + h.lies) / need).toFixed(4), Math.abs((h.air + h.lies) / need - 1) < .002, "1 ± 0,002"); const fog = (await held(nth("Воздух"))).air + (await held(nth("Вода"))).air; say(`${name}: воздух не сгустился, мкг`, (fog * 1e9).toFixed(1), fog < 1e-9, "< 1"); }
  // Щепотка падает, как одна крупинка: воздух за собой не тянет. Закон – Ferguson и Church, 2004.
  for (const name of ["Мелкий песок", "Мука"]) { const k = puff(name, 6e-4, 1, 0), { speck: d, grit } = b.scene().kinds[k].floats, r = (grit - 1.19) / 1.19 * 9.81, need = r * d * d / (18 * 1.53e-5 + Math.sqrt(.75 * r * d ** 3)), part = name === "Мука" ? 60 : 6; await b.run(4); const one = (await held(k)).high; await b.run(part); const two = (await held(k)).high, v = (one - two) / part * 60; say(`${name}: падает, м/с`, v.toFixed(3), Math.abs(v / need - 1) < .05, `${need.toFixed(3)} ± 5 %`); }
  // Облако той же муки тяжелее воздуха и падает быстрее одной крупинки.
  { const k = puff("Мука", 30, 4, 0); await b.run(8); const one = (await held(k)).high; await b.run(12); const v = (one - (await held(k)).high) / 12 * 60; say("облако муки падает быстрее одной крупинки, м/с", v.toFixed(2), v > .2, "> 0,2"); }
  // Тянет к точке: песок собирается в шар не плотнее насыпанного, и его не прибывает. До проверки счёт переполнялся, и из 60 г выходило полтора килограмма.
  { const was = document.getElementById("pull").value; document.getElementById("pull").value = "К центру"; b.open("air"); b.stop(); b.scene().breathes = () => []; const e = b.scene().reach.low; b.use(4, [e[0] + .1, e[1] + .15, e[2] + .25]); await b.run(60); b.drop(); await b.run(240); const k = nth("Мелкий песок"), h = await held(k), d = await b.read("store"), v = b.scene().size ** 3; let most = 0; for (let i = 24 + k; i < d.length; i += KG) most = Math.max(most, d[i] / v);
    say("к центру: песка, г, из 60", ((h.air + h.lies) * 1e3).toFixed(2), Math.abs((h.air + h.lies) * 1e3 - 60) < .1, "60 ± 0,1"); say("к центру: гуще всего, кг/м³", most.toFixed(0), most > 1200 && most < 1610, "как насыпанный, 1600"); document.getElementById("pull").value = was; }
  // Лабиринт: дым находит выход, хотя путь трижды ведёт вниз, а в тупик внизу справа не заходит.
  { b.open("smoke"); b.stop(); await b.run(480); const s = b.scene(), k = nth("Дым"), d = await b.read("store"), m = s.cells.map(c => c + 1), at = (a, r) => { let q = 0; for (let y = 0; y < 4; y++) for (let x = 0; x < 4; x++) q += d[(2 + 6 + a * 5 + 1 + x + m[0] * (1 + 8 + r * 5 + 1 + y + m[1] * 5)) * KG + 24 + k]; return q; }, out = at(5, 5) / at(0, 1), dead = at(5, 0) / at(0, 1); say("лабиринт через 8 с: у выхода и в тупике к тому, что у входа", `${out.toFixed(2)} и ${dead.toFixed(3)}`, out > .3 && dead < .05, "> 0,3 и < 0,05"); }
  // Ступени: холодный дым стекает ниже верхней площадки, тёплый из того же места – нет.
  { const low = async n => { b.open("steps"); b.stop(); b.scene().breathes = () => []; const s = b.scene(), e = s.reach.low, k = nth("Дым"); b.use(n, [e[0] + .1, e[1] + .35, e[2] + .1]); await b.run(480); b.drop(); const d = await b.read("store"), m = s.cells.map(c => c + 1); let all = 0, down = 0; for (let i = 0; i < m[0] * m[1] * m[2] - 1; i++) { const g = d[i * KG + 24 + k]; all += g; if ((Math.floor(i / m[0]) % m[1]) * s.size - e[1] < .28) down += g; } return down / all; }, cold = await low(0), warm = await low(1); say("ступени: ниже верхней площадки холодного и тёплого дыма, доли", `${cold.toFixed(2)} и ${warm.toFixed(3)}`, cold > .3 && warm < .05, "> 0,3 и < 0,05"); }
  // Комната с горячим дымом остывает о стены. Сколько осело, решает только то, насколько остыло: доля = 1 − (T/T₀)^(Pr·K) – теплоту и крупинки к стенке несёт один слой (Batchelor и Shen, 1985). K – по Талботу, с ним сходится опыт NIST (TN 1985).
  for (const [name, bead, inner] of [["Копоть", 3e-8, .3], ["Дым", 3e-7, .3]]) {
    const q = s(), low = q.reach.low; let n = 0; q.warmth = q.outsideWarmth = 493; q.gap = false; q.breathes = () => n++ < 1 ? [{ at: low.map((v, a) => (v + q.reach.high[a]) / 2), radius: 1.5, speed: [0, 0, 0], warmth: 493, made: q.kinds.findIndex(k => k.name === name), rate: .5 }] : []; put(q); await b.run(2); const k = nth(name);
    const mean = async () => { const t = await b.read("seen"), w = await b.read("before"); let a = 0, c = 0; for (let i = 0; i < t.length; i += 4) if (w[i + 3] === 0) { a += 1 / t[i]; c++; } return c / a; };
    const first = await held(k), hot = await mean(); await b.run(600); const last = await held(k), cool = await mean(), mid = (293 + (hot + cool) / 2) / 2, outer = .026 * (mid / 300) ** .82, path = 2 * .71 * outer / 1005 / (101325 * .029 / 8.314 / mid * Math.sqrt(8 * 8.314 * mid / Math.PI / .029)), kn = 2 * path / bead, r = outer / inner, K = 2.34 * (r + 2.18 * kn) * (1 + kn * (1.2 + .41 * Math.exp(-.88 / kn))) / ((1 + 3.42 * kn) * (1 + 2 * r + 4.36 * kn));
    const got = last.lies / (last.lies + last.air), need = 1 - (cool / hot) ** (.71 * K); say(`${name}: остыло с ${hot.toFixed(0)} до ${cool.toFixed(0)} К, осело, доля`, got.toFixed(3), Math.abs(got / need - 1) < .2, `${need.toFixed(3)} ± 20 %`);
  }
  // Без источника воздух только успокаивается.
  put(s()); const low = b.scene().reach.low; for (let t = 0; t < 30; t++) { b.hand({ at: [low[0] + .15 + t * .007, low[1] + .25, low[2] + .25], speed: [.5, 0, 0], radius: .06, way: [0, 0, 1], force: 25000 }); await b.run(1); } b.hand(null); await b.run(1); const e = [await force()]; for (const n of [30, 60, 180]) { await b.run(n); e.push(await force()); }
  say("ветер после взмаха, доли от начала", e.map(q => (q / e[0]).toFixed(3)).join(" "), e.every((q, n) => !n || q < e[n - 1]), "только убывает");
});
// Шар в густом. Скорость – по Стоксу; стенки квадратного бака тормозят в 1/(1 − 1,903λ + 2,09λ³ − 1,71λ⁵) раз, λ – поперечник шара к ширине бака (Happel и Bart, 1974; старшие члены – Haberman и Sayre, 1958; по памяти). Клетка в четыре десятых радиуса, поэтому ± 20 %.
await check("шар", async () => {
  const { HONEY, GLYCERIN, WATER } = b.STUFFS, l = .25, walls = 1 / (1 - 1.903 * l + 2.09 * l ** 3 - 1.71 * l ** 5), put = (m, d) => { b.build(b.ball(m, d)); b.stop(); }, high = async () => (await b.things())[0].at[1] - b.scene().reach.low[1];
  for (const packs of [2500, 1900, 900, 600]) {
    put(HONEY, packs); await b.run(45); const from = await high(); let n = 0, now = from; while (n < 600 && Math.abs(now - from) < .1) { await b.run(10); n += 10; now = await high(); }
    const u = (now - from) / (n / 60), need = -2 / 9 * (packs - 1420) * 9.81 * .025 ** 2 / 14.34 / walls; say(`мёд, шар ${packs}: скорость, мм/с`, (u * 1e3).toFixed(1), Math.abs(u / need - 1) < .2, `${(need * 1e3).toFixed(1)} ± 20 %`);
  }
  put(HONEY, 240); let top = 0; for (let k = 0; k < 40; k++) { await b.run(15); top = Math.max(top, await high()); } say("мёд, пробка: выше всего, см", (top * 100).toFixed(1), top < .31, "меньше 31: из мёда не выпрыгивает");
  for (const [packs, need] of [[600, .6], [917, .919]]) { put(WATER, packs); await b.run(900); const y = []; for (let k = 0; k < 10; k++) { await b.run(12); y.push(await high()); }
    // уровень воды с шаром на плаву: сколько шар вытеснил, столько и прибавил. Погружённый слой шара – до высоты t: доля t²(3 − t)/4, t в радиусах
    let t = 1; for (let k = 0; k < 40; k++) t -= (t * t * (3 - t) / 4 - packs / 998) / (t * (6 - 3 * t) / 4); const bulk = 4 / 3 * Math.PI * .025 ** 3, level = .28 + (packs / 998 - 1) * bulk / .04, at = level - t * .025 + .025, mean = y.reduce((a, q) => a + q) / 10;
    say(`вода, шар ${packs}: середина, мм`, (mean * 1e3).toFixed(1), Math.abs(mean - at) < .003, `${(at * 1e3).toFixed(1)} ± 3`); say(`вода, шар ${packs}: качка через 15 с, мм`, ((Math.max(...y) - Math.min(...y)) * 1e3).toFixed(2), Math.max(...y) - Math.min(...y) < .003, "меньше 3"); }
});
// Две жидкости. Масло под водой всплывает до конца; молоко рядом с водой растекается понизу со скоростью из опыта с перегородкой; равные не движутся.
await check("две жидкости", async () => {
  const { DYED, OIL, WATER, MILK, INK } = b.STUFFS;
  const look = async () => { const s = b.scene(), p = await b.read(), x = await b.read("mixes"), low = s.reach.low, n = s.kinds.length, two = s.kinds.findIndex(k => k.name.endsWith("вторая")), cells = new Map(); let E = 0, front = 0, sums = [0, 0];
    for (let i = 0; i < p.length / 4; i++) { const v = [0, 0]; for (let k = 0; k < n; k++) v[k === two ? 1 : 0] += x[i * 12 + k] / s.kinds[k].density; const all = v[0] + v[1]; if (all <= 0) continue; const y = p[i * 4 + 1] - low[1]; for (let k = 0; k < n; k++) E += x[i * 12 + k] * 9.81 * y; sums[0] += v[0]; sums[1] += v[1];
      const c = [0, 1, 2].map(a => Math.floor(p[i * 4 + a] / s.size)).join(), o = cells.get(c) ?? [0, 0]; o[0] += v[0]; o[1] += v[1]; cells.set(c, o); if (v[1] > v[0] && y < .02) front = Math.max(front, .15 - (p[i * 4] - low[0])); }
    const far = [...cells.values()].filter(o => o[1] > .1 * (o[0] + o[1]) && o[0] > .1 * (o[0] + o[1])).length / cells.size; return { E, front, far, sums }; };
  const put = s => { b.build(s); b.stop(); };
  put(b.duo(DYED, OIL, null, "under")); let was = await look(); const start = was; let rises = 0; for (let k = 0; k < 10; k++) { await b.run(60); const now = await look(); rises = Math.max(rises, now.E - was.E); was = now; }
  say("масло под водой, 10 с: смешанных клеток, %", (was.far * 100).toFixed(1), was.far < .02, "меньше 2"); say("масло под водой: энергия положения прибывала, мДж", (rises * 1e3).toFixed(0), rises < .01, "меньше 10"); say("масло под водой: пропало, мл", ((start.sums[1] - was.sums[1]) * 1e6).toFixed(1), Math.abs(start.sums[1] - was.sums[1]) < 2e-6, 0);
  put(b.duo(WATER, MILK, null, "beside")); await b.run(30); const one = await look(); await b.run(40); const two = await look(), speed = (two.front - one.front) / (40 / 60), waves = Math.sqrt(9.81 * (1030 - 998) / 1014 * .15);
  say("молоко понизу: скорость языка в долях √(g'H)", (speed / waves).toFixed(2), speed / waves > .42 && speed / waves < .52, "0,5 без нескольких % (Shin и др., 2004)");
  put(b.duo(WATER, INK, 1, "beside")); const calm0 = await look(); await b.run(600); const calm = await look(); say("краска той же плотности, 10 с: смешанных клеток, %", (calm.far * 100).toFixed(1), calm.far < calm0.far + .02, "как вначале");
});
for (const [c, frames] of [["dip", 2700], ["melt", 5400]]) await check(`долго, ${c}`, async () => {
  { b.build(b.forge(b.SUBSTANCES[0], c)); let top = 0; for (let f = 0; f < frames; f += 300) { await b.run(300); top = Math.max(top, (await look()).max); } const v = await look(); say(`Вода, ${c}, ${frames / 60} с: ушло частиц и самая быстрая, м/с`, `${v.all - v.n} ${top.toFixed(1)}`, v.all - v.n < .002 * v.all && top < 3, "< 0,2 % и < 3"); }
});
await check("время", async () => { b.build(b.wave(120000)); const t = performance.now(); await b.run(300); const ms = (performance.now() - t) / 300; b.build(b.pot(b.SUBSTANCES[0], 1, 371.5, 80000, "open")); await b.run(60); const u = performance.now(); await b.run(300); say("волна и кипение, мс на кадр", ms.toFixed(1) + " " + ((performance.now() - u) / 300).toFixed(1), true, "смотреть"); });
return { out };
