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
await check("крышка", async () => {
  vessel("void", "Холодная крышка", 0, "Земля"); await b.run(300); const a = await look(); say("пустота, не испаряется, мм/с", a.rms.toFixed(2), a.rms < 0.5, "< 0,5");
  const m = b.scene().cells.map(c => c * b.scene().size / 2); await swipe(t => [m[0] - .13 + t * .26, .1, m[2]], [1.2, 0, 0], .04); await b.run(2400); const c = await look(); say("через 40 с после пальца, мм/с", c.rms.toFixed(0), c.rms < 45, "< 45, затихает");
  vessel("void", "Холодная крышка", 1, "Земля"); await b.run(1500); const e = await look(), g = (await b.audit()).homes[1][0] * 1e3; say("испаряется под крышкой, мм/с", e.rms.toFixed(1), e.rms < 15, "< 15"); say("пара под крышкой, г", g.toFixed(3), g > .13 && g < .35, "около 0,25: насыщение при 20 °C");
});
await check("вакуум", async () => {
  vessel("void", "Сетка сверху", 1, "Земля"); const f = await b.audit(), m0 = f.homes[0][0], z = total(f); let q, worst = 0;
  for (let k = 0; k < 6; k++) { await b.run(180); worst = Math.max(worst, (await look()).max); } q = await b.audit();
  const kg = q.homes[0][0], t = (q.homes[0][8] / kg - 334e3) / 4186, need = m0 * 4186 * (20 - t) / 2.48e6, lost = m0 - kg;
  say("вакуум остудил до, °C", t.toFixed(1), t < 12, "< 12"); say("испарилось на джоуль против формулы", (lost / need).toFixed(3), Math.abs(lost / need - 1) < .08, "1 ± 0,08"); say("самая быстрая частица, м/с", worst.toFixed(1), worst < 12, "< 12"); say("пропало воды, мг", ((total(q)[0] - z[0]) * 1e6).toFixed(0), Math.abs(total(q)[0] - z[0]) < 5e-5, "± 50");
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
  // Густое: край идёт как 1,411 (g A³ t / 3ν)^⅕ (Хапперт, 1982). Столбик помнит себя первую половину секунды, поэтому сверяем в конце первой.
  for (const [n, nu] of [["HONEY", 7.43 / 1420], ["GLYCERIN", 1.41 / 1261]]) { const s = b.spread([b.STUFFS[n]]); b.build(s); await b.run(60); const x = await edge(s.size) / (1.411 * (9.81 * .0024 ** 3 / (3 * nu)) ** .2); say(`${b.STUFFS[n].name}: край через секунду, доля от формулы`, x.toFixed(2), Math.abs(x - 1) < .15, "1 ± 0,15"); }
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
// Кубик 4 × 4 × 3 см в пустом холодном сосуде: положить, толкнуть, раскрутить, наклонить.
const lone = (speed, spin, down, tilt, high = .06) => {
  const s = b.forge(b.SUBSTANCES[0], "drop"), d = s.pour(30).drops, n = d.length / 6, m = [0, 1, 2].map(a => { let q = 0; for (let i = 0; i < n; i++) q += d[i * 6 + a] / n; return q; });
  s.warmth = s.outsideWarmth = 190; s.heats.fill(190); s.outside = 0; s.gravity = [0, -down, 0]; const mid = [s.cells[0] * s.size / 2, high, s.cells[2] * s.size / 2], C = Math.cos(tilt), Z = Math.sin(tilt);
  for (let i = 0; i < n; i++) {
    const q = [0, 1, 2].map(a => d[i * 6 + a] - m[a]), x = [C * q[0] - Z * q[1], Z * q[0] + C * q[1], q[2]], w = [spin[1] * x[2] - spin[2] * x[1], spin[2] * x[0] - spin[0] * x[2], spin[0] * x[1] - spin[1] * x[0]];
    for (let a = 0; a < 3; a++) { d[i * 6 + a] = mid[a] + x[a]; d[i * 6 + 3 + a] = speed[a] + w[a]; }
  }
  s.start = () => d; s.pour = () => null; b.build(s);
};
const state = async () => {
  const p = await b.read(), v = await b.read("motion"), n = p.length / 4, at = [0, 0, 0], u = [0, 0, 0], l = [0, 0, 0]; let low = 9;
  for (let i = 0; i < n; i++) { low = Math.min(low, p[i * 4 + 1]); for (let a = 0; a < 3; a++) { at[a] += p[i * 4 + a] / n; u[a] += v[i * 12 + a * 4] / n; } }
  for (let i = 0; i < n; i++) { const x = [0, 1, 2].map(a => p[i * 4 + a] - at[a]), q = [0, 1, 2].map(a => v[i * 12 + a * 4] - u[a]); for (let a = 0; a < 3; a++) l[a] += (x[(a + 1) % 3] * q[(a + 2) % 3] - x[(a + 2) % 3] * q[(a + 1) % 3]) / n; }
  return { at, u, l, low, pace: Math.hypot(...u) * 1e3 };
};
await check("кусок", async () => {
  lone([0, 0, 0], [2, 3, 1], 0, 0); await b.run(1); const a = await state(); await b.run(1200); const c = await state(), kept = Math.hypot(...c.l) / Math.hypot(...a.l), turn = Math.hypot(...c.l.map((q, k) => q - a.l[k])) / Math.hypot(...a.l);
  say("вертится в пустоте 20 с: момент остался, доля, и отклонился", `${kept.toFixed(3)} ${turn.toFixed(3)}`, Math.abs(kept - 1) < .02 && turn < .04, "1 ± 0,02 и < 0,04"); say("сам не поехал, мм/с", c.pace.toFixed(2), c.pace < .5, "< 0,5");
  lone([0, 0, 0], [0, 0, 0], 9.81, 0); await b.run(5); const f = (await state()).u[1]; say("падает, м/с через 5 кадров", f.toFixed(3), Math.abs(f + 9.81 * 5 / 60) < .01, "-0,818 ± 0,01"); await b.run(115); const d = await state(); say("лежит: скорость, мм/с, и высота середины, мм", `${d.pace.toFixed(2)} ${(d.at[1] * 1e3).toFixed(1)}`, d.pace < 1 && Math.abs(d.at[1] - .0201) < .001, "< 1 и 20,1 ± 1");
  lone([0, 0, 0], [0, 0, 0], 9.81, .35); await b.run(120); const e = await state(); say("упал углом – лёг: скорость и высота", `${e.pace.toFixed(2)} ${(e.at[1] * 1e3).toFixed(1)}`, e.pace < 3 && Math.abs(e.at[1] - .0201) < .001, "< 3 и 20,1 ± 1");
  // Скользит по алюминию: трение √(0,05 · 1) = 0,22, путь v²/(2µg).
  lone([.3, 0, 0], [0, 0, 0], 9.81, 0, .0189); await b.run(60); const h = await state(), way = .3 ** 2 / (2 * Math.sqrt(.05) * 9.81), gone = h.at[0] - b.scene().cells[0] * b.scene().size / 2; say("проскользил до остановки, мм", (gone * 1e3).toFixed(1), Math.abs(gone - way) < .004 && h.pace < 3, `${(way * 1e3).toFixed(1)} ± 4`);
  await b.run(600); const k = await state(); say("стоит: уполз за 10 с, мм", (Math.hypot(k.at[0] - h.at[0], k.at[2] - h.at[2]) * 1e3).toFixed(2), Math.hypot(k.at[0] - h.at[0], k.at[2] - h.at[2]) < 1e-3, "< 1");
});
// Два кубика 4 × 4 × 3 см: где стоят середины, клеток, и как движутся.
const pair = async (spots, down) => {
  const s = b.forge(b.SUBSTANCES[0], "drop"), h = s.size, d = s.pour(30).drops, f = s.pour(30).faces, n = d.length / 6, m = [0, 1, 2].map(a => { let q = 0; for (let i = 0; i < n; i++) q += d[i * 6 + a] / n; return q; });
  s.warmth = s.outsideWarmth = 190; s.heats.fill(190); s.outside = 0; s.gravity = [0, -down, 0]; s.capacity = n * 2;
  const at = spots.map(({ at, speed }) => ({ warmth: 190, faces: f, drops: d.map((v, i) => i % 6 < 3 ? v - m[i % 6] + at[i % 6] * h : speed[i % 6 - 3]) }));
  s.start = () => new Float32Array(0); s.puts = at; s.pour = () => null; b.build(s);
  return async () => { const p = await b.read(), v = await b.read("motion"), k = await b.read("mixes"); return [0, 1].map(q => { const o = { at: [0, 0, 0], u: [0, 0, 0], kin: new Set() }; for (let i = q * n; i < q * n + n; i++) { for (let a = 0; a < 3; a++) { o.at[a] += p[i * 4 + a] / n / h; o.u[a] += v[i * 12 + a * 4] / n; } o.kin.add(k[i * 12 + 10]); } return o; }); };
};
await check("шар на полу", async () => {
  // Касается поверхность, а не середины частиц: шар стоит на высоте своего радиуса и не входит в стекло.
  b.open("ice"); b.stop(); const s = b.scene(), { low, high } = s.reach, k = s.tools.findIndex(t => t.kind === "throw"), R = s.tools[k].radius, n = (await b.read()).length / 4; b.use(k, [s.cells[0] * s.size * .75, low[1] + R, high[2] - R]); await b.run(240);
  const p = await b.read(), all = p.length / 4 - n, c = [0, 0, 0]; for (let i = n; i < n + all; i++) for (let a = 0; a < 3; a++) c[a] += p[i * 4 + a] / all; const sunk = [c[1] - low[1], high[2] - c[2]].map(d => (R - d) * 1e3);
  say("утоплен в пол и в стекло, мм", sunk.map(d => d.toFixed(1)).join(" "), Math.abs(sunk[0]) < .1 * s.size * 1e3 && sunk[1] < .1 * s.size * 1e3, "< 3,6: десятая клетки");
});
await check("два куска", async () => {
  const c = b.forge(b.SUBSTANCES[0], "drop").cells[0] / 2, apart = q => q[0].kin.size === 1 && q[1].kin.size === 1 && [...q[0].kin][0] !== [...q[1].kin][0], pace = q => Math.max(...q.map(o => Math.hypot(...o.u))) * 1e3;
  let see = await pair([{ at: [c, 5, c], speed: [0, 0, 0] }, { at: [c + 1, 12, c + 1], speed: [0, 0, 0] }], 9.81); await b.run(300); let q = await see();
  say("стопка: между серединами, клеток", (q[1].at[1] - q[0].at[1]).toFixed(2), Math.abs(q[1].at[1] - q[0].at[1] - 6) < .15, "6 ± 0,15"); say("стопка: скорость, мм/с, и куски остались двумя", `${pace(q).toFixed(2)} ${apart(q)}`, pace(q) < 3 && apart(q), "< 3 и true"); const was = q[1].at; await b.run(600); q = await see(); say("стопка: верхний уполз за 10 с, мм", (Math.hypot(q[1].at[0] - was[0], q[1].at[2] - was[2]) * 5).toFixed(2), Math.hypot(q[1].at[0] - was[0], q[1].at[2] - was[2]) * 5 < 1, "< 1");
  see = await pair([{ at: [c, 5, c], speed: [0, 0, 0] }, { at: [c + 5.5, 12, c], speed: [0, 0, 0] }], 9.81); await b.run(300); q = await see(); say("висит краем – свалился: высота над нижним, клеток", (q[1].at[1] - q[0].at[1]).toFixed(2), q[1].at[1] - q[0].at[1] < 4.5, "< 4,5");
  see = await pair([{ at: [c - 5, 12, c], speed: [.3, 0, 0] }, { at: [c + 5, 12, c], speed: [-.1, 0, 0] }], 0); await b.run(5); q = await see(); say("столкнулись в пустоте: скорости, мм/с", q.map(o => (o.u[0] * 1e3).toFixed(0)).join(" "), q.every(o => Math.abs(o.u[0] - .1) < .01), "обе 100 ± 10: импульс пополам"); say("столкнулись: между серединами, клеток", (q[1].at[0] - q[0].at[0]).toFixed(2), Math.abs(q[1].at[0] - q[0].at[0] - 8) < .2, "8 ± 0,2");
  see = await pair([{ at: [c, 4.02, c], speed: [0, 0, 0] }, { at: [c - 2, 10.04, c], speed: [.25, 0, 0] }], 9.81); await b.run(90); q = await see(); const way = .25 ** 2 / (2 * .05 * 9.81) * 1e3 / 5, slid = q[1].at[0] - q[0].at[0] + 2; say("проехал по нижнему, клеток", slid.toFixed(2), slid > 1 && slid < way, `трение льда о лёд 0,05: один прошёл бы ${way.toFixed(1)}, нижний увлекается, поэтому меньше`);
});
// Чужое твёрдое в воде: тяжёлое тонет, лёгкое всплывает. Разгон – (r − 1) / (r + C) от тяжести, где C – вода, которую кусок тащит с собой. Для этого кубика в этом сосуде C = 0,96: посчитано отдельно, потоком без вязкости на сетке вчетверо мельче.
// Тела-формы в воде: осадка по Архимеду, лежат на дне, сами никуда не едут.
await check("берег", async () => {
  const lone = async (packs, seconds) => {
    b.open("float"); b.stop(); const s = b.scene(), h = s.size, k = s.kinds.findIndex(m => m.name === "Сосна"), [plank] = s.yard.things.filter(t => !t.fixed), half = .05;
    s.kinds = s.kinds.map((m, i) => i === k ? { ...m, packs } : m); s.yard = { ...s.yard, things: [...s.yard.things.filter(t => t.fixed), { ...plank, at: [2 * h + .504, h + .36, 2 * h + .306] }] };
    const c = [2 * h + .504, h + .36, 2 * h + .306], wide = [.14, .05, .08], st = s.start(), keep = []; for (let i = 0; i < st.length; i += 6) if (!wide.every((v, a) => Math.abs(st[i + a] - c[a]) < v)) keep.push(...st.slice(i, i + 6)); s.start = () => new Float32Array(keep); b.build(s); await b.run(seconds * 60);
    let y = 0, side = 0; for (let i = 0; i < 40; i++) { await b.run(15); const q = (await b.things()).find(q => !q.fixed); y += (q.at[1] - h) / 40; side += (q.speed[0] ** 2 + q.speed[2] ** 2) / 40; }
    const p = await b.read(); let n = 0; for (let i = 1; i < p.length; i += 4) if (p[i] > -9) n++;
    const room = 28 * 17 * h * h, body = .28 * .1 * .16; return { sunk: (n * (h / 2) ** 3 / room - y + half) / (2 * half - body / room), side: Math.sqrt(side) * 1e3, y, n };
  };
  for (const r of [.35, .5, .7]) { const q = await lone(r * 998, 40); say(`доска плотности ${r}: погружено, доля`, q.sunk.toFixed(3), Math.abs(q.sunk - r) < .02, `${r} ± 0,02`); say("сама поехала вбок, мм/с", q.side.toFixed(0), q.side < 20, "< 20: за 40 с всё успокоилось"); }
  b.open("float"); b.stop(); await b.run(600); const rest = (await b.things()).filter(q => !q.fixed), h = b.scene().size, low = rest.filter(q => q.at[1] < .15), y = low.map(q => ((q.at[1] - h) * 1e3).toFixed(1)).join(" ");
  say("стекло и гранит лежат на дне: середины, мм", y, low.length === 2 && Math.abs(low[0].at[1] - h - .03) < .001 && Math.abs(low[1].at[1] - h - .08) < .001, "30 и 80 ± 1"); say("и стоят, мм/с", Math.max(...low.map(q => Math.hypot(...q.speed) * 1e3)).toFixed(2), low.every(q => Math.hypot(...q.speed) < 2e-3), "< 2");
  // Быстрый стальной шар в стекло под водой: ничего не пропало и не взорвалось.
  const s = b.scene(); for (let k = 0; k < 6; k++) { b.use(0, [.4 + .05 * k, .1, .35]); await b.run(40); } await b.run(200); const v = await look(), all = (await b.things()).filter(q => !q.fixed), at = Math.max(...all.map(q => Math.hypot(...q.speed)));
  say("после шести шаров: тел, самое быстрое тело и вода, м/с", `${all.length} ${at.toFixed(2)} ${v.max.toFixed(2)}`, all.length >= 10 && at < 1 && v.max < 3 && all.every(q => q.at.every(Number.isFinite)), "от 10, < 1 и < 3");
});
await check("рецепты", async () => {
  // Каждая сцена из рецепта: ничего не пропало, никто не раскалился сам, куски не слиплись и не разлетелись.
  for (const [name, tool] of [["float", 0], ["water", null], ["pool", 0], ["still", 0], ["thaw", null], ["ice", 1], ["rime", 0]]) {
    b.open(name); b.stop(); const z = total(await b.audit()), s = b.scene(), hottest = Math.max(s.warmth, s.outsideWarmth, ...s.puts.map(d => d.warmth), ...s.tools.map(t => t.kind === "air" ? 0 : t.warmth));
    if (tool !== null) b.use(tool, s.look); await b.run(600); b.drop();
    const v = await look(), a = total(await b.audit()).map((q, k) => q - z[k]), se = await b.read("seen"), x = await b.read("mixes"), p = await b.read(); let top = 0, low = 1e9, through = 0;
    for (let i = 0; i < se.length; i += 4) top = Math.max(top, se[i]);
    if (name === "ice") { for (let i = 0; i < p.length / 4; i++) if (x[i * 12] > 0 && x[i * 12 + 9] > 0) low = Math.min(low, p[i * 4 + 1]); for (let i = 0; i < p.length / 4; i++) if (x[i * 12 + 9] === 0 && p[i * 4 + 1] < low && Math.hypot(p[i * 4] - s.look[0], p[i * 4 + 2] - s.look[2]) < 3 * s.size) through++; }
    say(`${s.name}: пропало, г и кДж`, `${(a[0] * 1e3).toFixed(2)} ${(a[8] / 1e3).toFixed(2)}`, Math.abs(a[0]) < 5e-3 && Math.abs(a[8]) < 2e3, "± 5 и ± 2");
    say(`${s.name}: горячее всего, К, и самое быстрое, м/с`, `${top.toFixed(0)} ${v.max.toFixed(1)}`, top < hottest + 15 && v.max < 6, `< ${hottest + 15} и < 6`);
    if (name === "rime") { const n = s.puts[0].drops.length / 6; let y = 0; for (let i = 0; i < n; i++) y += p[i * 4 + 1] / n; const up = (y - s.size - .0375) * 1e3; say("Наледь: плита приподнялась, мм", up.toFixed(1), Math.abs(up) < .1 * s.size * 1e3, "< 1,5: сталь в воде лежит на дне"); }
    if (name === "ice") { const more = p.length / 4 - s.puts.reduce((n, d) => n + d.drops.length / 6, 0); say(`${s.name}: прямо под струёй оказалось, доля налитого`, (through / more).toFixed(3), through < .1 * more, "< 0,1: вода стекает с краёв, а не сквозь лёд"); };
  }
});
await check("плотность", async () => {
  for (const [name, packs] of [["тяжёлое", 11000], ["лёгкое", 300]]) {
    const s = b.forge(b.SUBSTANCES[0], "drop"), h = s.size, lump = s.pour(30).drops, r = packs / 998, own = lump.length / 6;
    for (let i = 1; i < lump.length; i += 6) lump[i] -= 11 * h;
    const fill = s.start(), inside = (x, y, z) => { const m = s.cells[0] / 2; return Math.abs(x / h - m) < 4 && Math.abs(z / h - m) < 4 && y / h > 4 && y / h < 10; }, rest = [];
    for (let i = 0; i < fill.length; i += 6) if (!inside(fill[i], fill[i + 1], fill[i + 2])) rest.push(...fill.slice(i, i + 6));
    s.kinds = [...s.kinds, { ...b.SUBSTANCES[0], name, packs, melts: 1000, boils: 3000, volatile: 0 }]; s.pours = [1, 0, 0, 0, 0]; s.thick = [...s.thick, 0]; s.air = [...s.air, 0];
    s.warmth = 293; s.heats.fill(293); s.start = () => new Float32Array(rest); s.pour = () => null; s.puts = [{ drops: lump, warmth: 293, made: 4 }]; b.build(s);
    const from = rest.length / 6, see = async () => { const p = await b.read(), v = await b.read("motion"); let y = 0, u = 0; for (let i = from; i < from + own; i++) { y += p[i * 4 + 1] / own; u += v[i * 12 + 4] / own; } return { y, u }; };
    await b.run(3); const a = (await see()).u * 20 / 9.81, need = (1 - r) / (r + .96); say(`${name}: разгон в воде, доля тяжести`, a.toFixed(3), Math.abs(a / need - 1) < .15, `${need.toFixed(3)} ± 15 %`);
    await b.run(900); const e = await see(), level = h * (1 + (from + own * Math.min(r, 1)) / s.rest / 400), sunk = (level - (e.y - 3 * h)) / (6 * h), v = await look(); for (let k = 1; k < 8; k++) { await b.run(30); v.rms += (await look()).rms; } v.rms /= 8; // качка неровная: среднее за 4 с
    if (r > 1) say(`${name}: лежит на дне, середина, клеток от дна`, (e.y / h - 1).toFixed(2), Math.abs(e.y / h - 4) < .3, "3 ± 0,3"); else say(`${name}: погружено, доля`, sunk.toFixed(3), Math.abs(sunk - r) < .05, `${r.toFixed(3)} ± 0,05`);
    say(`${name}: успокоилось, мм/с, и осталось частиц, доля`, `${v.rms.toFixed(1)} ${(v.n / v.all).toFixed(4)}`, v.rms < 20 && v.n === v.all, "< 20 и 1");
  }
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
        for (let i = 0; i < p.length / 4; i++) if (k[i * 12 + 9] > 0 && !(k[i * 12 + 3] > 0)) { const y = (p[i * 4 + 1] - low) / scene.size; if (y > 0 && y < 3) deep++; if (y >= 4 && y < 7) high++; }
        say(`${name}: корка вверху бруска против низа`, (high / deep).toFixed(2), deep > 50 && high > .5 * deep, "> 0,5");
        const at = scene.grip.who * 4, was = p[at + 1]; b.lead([scene.grip.at[0], was + .04, scene.grip.at[2]]); await b.run(60); const q = await b.read(); say(`${name}: брусок подняли на 40 мм, поднялся на`, ((q[at + 1] - was) * 1e3).toFixed(1), Math.abs(q[at + 1] - was - .04) < 1e-3, "40 ± 1");
      }
      if (c === "freeze") { const cold = s.melts > 390 ? 293.15 : 100, area = (20 * scene.size) ** 2, need = layer(s, cold, scene.warmth, 12 * scene.size, 15) * area, got = f.homes[0][8] - a.homes[0][8]; say(`${name}: отдано плите за 15 с, кДж`, `${(got / 1e3).toFixed(1)} из ${(need / 1e3).toFixed(1)}`, Math.abs(got / need - 1) < .15, "± 15 %"); }
      if (c === "drop" && s.packs < s.density) {
        const p = await b.read(), k = await b.read("mixes"), h = scene.size; let y = 0, n = 0;
        for (let i = 0; i < p.length / 4; i++) if (k[i * 12 + 9] > 0) { y += p[i * 4 + 1]; n++; }
        const level = h * (1 + (p.length / 4) / scene.rest / 400 - (1 - s.packs / s.density) * n / scene.rest / 400), out = y / n + 3 * h - level; say(`${name}: торчит из воды, доля`, (out / (6 * h)).toFixed(3), Math.abs(out / (6 * h) - (1 - s.packs / s.density)) < .05, (1 - s.packs / s.density).toFixed(3) + " ± 0,05");
      }
    }
  }
});
// Редкие взрывы видны только в долгом прогоне: пузырёк, который «остыл» до сжижения воздуха, ждёт своего часа минуту.
for (const [c, frames] of [["dip", 2700], ["melt", 5400]]) await check(`долго, ${c}`, async () => {
  { b.build(b.forge(b.SUBSTANCES[0], c)); let top = 0; for (let f = 0; f < frames; f += 300) { await b.run(300); top = Math.max(top, (await look()).max); } const v = await look(); say(`Вода, ${c}, ${frames / 60} с: ушло частиц и самая быстрая, м/с`, `${v.all - v.n} ${top.toFixed(1)}`, v.all - v.n < .002 * v.all && top < 3, "< 0,2 % и < 3"); }
});
await check("время", async () => { b.build(b.wave(120000)); const t = performance.now(); await b.run(300); const ms = (performance.now() - t) / 300; b.build(b.pot(b.SUBSTANCES[0], 1, 371.5, 80000, "open")); await b.run(60); const u = performance.now(); await b.run(300); say("волна и кипение, мс на кадр", ms.toFixed(1) + " " + ((performance.now() - u) / 300).toFixed(1), true, "смотреть"); });
return { out };
