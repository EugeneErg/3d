// Величины, которые видны в мире и которые можно сравнить между вариантами.
b.stop(); const o = {}, T0 = performance.now();
const see = async () => { const p = await b.read(), v = await b.read("motion"), h = []; let q = 0, y = 0, top = 0; for (let i = 0; i < p.length / 4; i++) { if (p[i * 4 + 1] < -9) continue; const e = v[i * 12] ** 2 + v[i * 12 + 4] ** 2 + v[i * 12 + 8] ** 2; q += e; top = Math.max(top, e); y += p[i * 4 + 1]; h.push(p[i * 4 + 1]); } return { pace: 1e3 * Math.sqrt(q / h.length), top: Math.sqrt(top), high: 1e3 * y / h.length }; };
const swipe = async m => { for (let k = 0; k < 20; k++) { b.hand({ at: [m[0] - .13 + k / 20 * .26, .1, m[2]], speed: [1.2, 0, 0], radius: .04, way: [-.49, -.35, -.8], force: 25000 }); await b.run(1); } b.hand(null); };
const mid = () => b.scene().cells.map(c => c * b.scene().size / 2), W = b.SUBSTANCES[0], put = (k, x) => { o[k] = Number(x.toPrecision(4)); console.log(Math.round((performance.now() - T0) / 1000), k, o[k]); };
if (only === "волна") { // столб воды рушится: далеко ли ушла, когда успокоилась
  b.build(b.wave(30000)); await b.run(60); const p = await b.read(); let x = 0; for (let i = 0; i < p.length; i += 4) x += p[i] / (p.length / 4); put("волна: середина через 1 с, м", x);
  await b.run(240); put("волна: скорость через 5 с, мм/с", (await see()).pace); await b.run(300); const s = await see(); put("волна: скорость через 10 с, мм/с", s.pace); put("волна: высота середины, мм", s.high);
}
if (only === "покой") { b.build(b.calm(30000)); await b.run(600); const s = await see(); put("покой: скорость, мм/с", s.pace); put("покой: высота середины, мм", s.high); }
if (only === "крышка") { // запертый газ над водой
  b.build(b.pot(W, 0, 293, 0, "lid")); await b.run(900); const s = await see(), a = await b.audit(); put("крышка: скорость, мм/с", s.pace); put("крышка: пара, г", a.homes[1][0] * 1e3);
  await swipe(mid()); await b.run(600); put("крышка: через 10 с после руки, мм/с", (await see()).pace);
}
if (only === "вакуум") { b.build(b.pot(W, 0, 293, 0, "mesh")); await b.run(600); const a = await b.audit(); put("вакуум: стало, °C", (a.homes[0][8] / a.homes[0][0] - 334e3) / 4186); }
if (only === "кипение") { b.build(b.pot(W, 1, 371.65, 80000, "open")); const f = await b.audit(); await b.run(600); let t = 0, h = 0; for (let k = 0; k < 10; k++) { await b.run(12); const s = await see(); t += s.pace / 10; h += s.high / 10; } const a = await b.audit();
  put("кипение: ушло воды, г", (f.homes[0][0] - a.homes[0][0]) * 1e3); put("кипение: пара в воздухе и снаружи, г", (a.homes[1][0] + a.homes[5][0]) * 1e3); put("кипение: скорость воды, мм/с", t); put("кипение: высота середины, мм", h); }
if (only === "лабиринт") { b.open("maze"); b.stop(); await b.run(1000); const p = await b.read(), s = b.scene(); let n = 0; for (let i = 0; i < p.length; i += 4) if (p[i] > 33 * s.size) n++; put("лабиринт: дошло до лотка", n); }
o["секунд"] = Math.round((performance.now() - T0) / 1000); o["замен"] = globalThis.SWAPPED ?? 0; return o;
