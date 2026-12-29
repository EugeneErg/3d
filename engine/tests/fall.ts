// Твёрдые тела против известных ответов: собирается в отдельную страницу, см. scripts/build-tests.mjs.
import { ballOf, brickOf, type Solid } from "../body/solid";
import { GLASS, GRANITE, STEEL, WATER, type Substance } from "../matter/substances";
import { atOnce } from "../device/build";
import type { Vec3 } from "../math/vector";
import { Bodies } from "../ways/gpu/bodies/bodies";
import { BodyPipes } from "../ways/gpu/bodies/pipes";
import { HEAD, LINKS, RECORD, SHAPE } from "../ways/gpu/bodies/store";
import type { Thing } from "../world/yard";

/** Номер вещества в проверках. Где излом не при чём, всё стальное. */
const LIGHTER: Substance = { ...STEEL, packs: 2650, grips: 0.5 }, HEAVY: Substance = { ...STEEL, grips: 0.5 };
const KINDS = [LIGHTER, GLASS, GRANITE, WATER, HEAVY];
type State = { at: Vec3; turn: number[]; speed: Vec3; spin: Vec3; alive: number; mass: number; reach: number; kind: number; faces: number; corners: number };
async function tests(): Promise<string[]> {
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" }), gpu = await adapter!.requestDevice(), out: string[] = [], pipes = new BodyPipes(gpu, atOnce(gpu));
  gpu.addEventListener("uncapturederror", e => out.length < 200 && out.push(`BAD  видеокарта: ${(e as GPUUncapturedErrorEvent).error.message.slice(0, 600)}`)); gpu.addEventListener("broken", e => out.push(`BAD  программа: ${JSON.stringify((e as CustomEvent).detail).slice(0, 900)}`));
  const say = (name: string, value: number, want: number, off: number) => out.push(`${Math.abs(value - want) <= off ? "ok  " : "BAD "} ${name}: ${value.toPrecision(4)} (надо ${want.toPrecision(4)} ± ${off})`);
  const thing = (solid: Solid, at: Vec3, more: Partial<Thing> = {}): Thing => ({ solid, kind: 0, at, ...more });
  const floor = (more: Partial<Thing> = {}) => thing(brickOf([4, 0.5, 4]), [0, -0.5, 0], { fixed: true, ...more });
  const world = (things: Thing[], gravity: Vec3 = [0, -9.81, 0], kinds = KINDS) => { const w = new Bodies(gpu, pipes, { seats: 64, shards: 192, crumb: 0.04 }, { gravity, pulls: [], kinds, size: 0.04, reach: { low: [0, 0, 0], high: [0, 0, 0] } }); for (const t of things) w.add(t); return w; };
  const run = async (w: Bodies, frames: number) => { for (let k = 0; k < frames; k++) { const e = gpu.createCommandEncoder(); w.frame(e); gpu.queue.submit([e.finish()]); if (k % 8 === 7) await gpu.queue.onSubmittedWorkDone(); } };
  const read = async (w: Bodies): Promise<State[]> => {
    const size = w.slots * RECORD * 4, b = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder(); e.copyBufferToBuffer(w.body, 0, b, 0, size); gpu.queue.submit([e.finish()]); await b.mapAsync(GPUMapMode.READ);
    const f = new Float32Array(b.getMappedRange().slice(0)), u = new Uint32Array(f.buffer); b.destroy(); return Array.from({ length: w.slots }, (_, i) => i).filter(i => u[i * RECORD + 31]).map(i => { const o = i * RECORD, v = (k: number) => [f[o + k]!, f[o + k + 1]!, f[o + k + 2]!] as Vec3; return { at: v(0), turn: [...f.slice(o + 4, o + 8)], speed: v(8), spin: v(12), alive: u[o + 31]!, mass: f[o + 3] ? 1 / f[o + 3]! : 0, reach: f[o + 15]!, kind: f[o + 23]!, faces: u[o + 27]!, corners: u[o + 25]! }; });
  };
  /** Площадь всей поверхности тел одного вещества, м²: грани складываем по их обходам. */
  const skin = async (w: Bodies, kind: number): Promise<number> => {
    const raw = await w.save(), n = RECORD * 4 + SHAPE * 16 + LINKS * 4 + 4; let all = 0;
    for (let at = HEAD * 4; at < raw.length; at += n) {
      const f = new Float32Array(raw.buffer, at + 4, RECORD), u = new Uint32Array(raw.buffer, at + 4, RECORD), p = new Float32Array(raw.buffer, at + 4 + RECORD * 4, SHAPE * 4), l = new Uint32Array(raw.buffer, at + 4 + RECORD * 4 + SHAPE * 16, LINKS), k = new Uint32Array(raw.buffer, at, 1)[0]!; if (f[23] !== kind || !f[3]) continue;
      for (let g = 0; g < u[27]!; g++) { const r = u[30]! - k * LINKS + g * 2, ring = Array.from({ length: l[r + 1]! }, (_, i) => { const c = l[l[r]! - k * LINKS + i]! * 4; return [p[c]!, p[c + 1]!, p[c + 2]!]; }), sum = [0, 0, 0]; ring.forEach((a, i) => { const b = ring[(i + 1) % ring.length]!; for (let q = 0; q < 3; q++) sum[q]! += (a[(q + 1) % 3]! * b[(q + 2) % 3]! - a[(q + 2) % 3]! * b[(q + 1) % 3]!) / 2; }); all += Math.hypot(...sum); }
    }
    return all;
  };
  const len = (v: Vec3) => Math.hypot(...v), check = async (name: string, body: () => Promise<void>) => { try { await body(); } catch (e) { out.push(`BAD  ${name}: ${e}`); } };

  await check("полёт", async () => { const w = world([thing(ballOf(0.1), [0, 5, 0], { speed: [2, 0, 0] })]); await run(w, 30); const [a] = await read(w); say("полёт: высота за 0,5 с, м", a!.at[1], 5 - 9.81 / 8, 0.02); say("полёт: вбок, м", a!.at[0], 1, 1e-3); });
  await check("вращение", async () => {
    // Дощечка, закрученная вокруг средней оси, кувыркается (Джанибеков), а момент и энергия вращения остаются.
    const s = brickOf([0.1, 0.02, 0.2]), w = world([thing(s, [0, 0, 0], { spin: [0.02, 0.01, 0].map((v, a) => v + [6, 0, 0][a]!) as Vec3 })], [0, 0, 0]); await run(w, 240); const [a] = await read(w); say("вращение: кувырок сохранил скорость, рад/с", len(a!.spin), 6, 1.5); say("вращение: место, м", len(a!.at), 0, 1e-4);
  });
  await check("лёг", async () => { const s = Math.SQRT1_2, w = world([floor(), thing(brickOf([0.1, 0.35, 0.09]), [0, 0.7, 0], { turn: [0.3 * s, 0.2, 0.35, 0.8].map(v => v / Math.hypot(0.3 * s, 0.2, 0.35, 0.8)) as [number, number, number, number] })]); await run(w, 300); const a = (await read(w))[1]!; say("брусок упал углом и лёг: высота середины, м", a.at[1], 0.095, 0.0052); say("лёг: скорость, мм/с", 1000 * len(a.speed), 0, 1); });
  await check("стопка", async () => { const w = world([floor(), ...[0, 1, 2, 3, 4].map(k => thing(brickOf([0.1, 0.05, 0.1]), [0, 0.051 + k * 0.102, 0]))]); await run(w, 120); const a = await read(w); await run(w, 480); const b = await read(w); say("стопка из пяти: верх, м", b[5]!.at[1], 0.45, 0.002); say("стопка: уползла за 8 с, мм", 1000 * Math.max(...b.map((q, i) => Math.hypot(q.at[0] - a[i]!.at[0], q.at[2] - a[i]!.at[2]))), 0, 0.5); });
  // Наклон задаём тяжестью: трение 0,5 держит до 26,57°.
  for (const [deg, slides] of [[25.5, false], [27.5, true]] as const) await check("наклон", async () => { const t = deg * Math.PI / 180, w = world([floor(), thing(brickOf([0.1, 0.03, 0.1]), [0, 0.0301, 0])], [9.81 * Math.sin(t), -9.81 * Math.cos(t), 0]); await run(w, 120); const a = (await read(w))[1]!; say(`наклон ${deg}°, скорость через 2 с, м/с`, len(a.speed), slides ? 2 * 9.81 * (Math.sin(t) - 0.5 * Math.cos(t)) : 0, slides ? 0.03 : 0.002); });
  await check("качение", async () => { const w = world([floor(), thing(ballOf(0.1), [0, 0.1, 0], { speed: [3, 0, 0] })]); await run(w, 90); const a = (await read(w))[1]!; say("шар пущен скользя, покатился: 5/7 скорости, м/с", a.speed[0], 3 * 5 / 7, 0.03); say("качение: ω·r, м/с", -a.spin[2] * 0.1, a.speed[0], 0.02); });
  // Отскок по Johnson (1985), посчитанный здесь заново: смятая лунка и то, что вернула упругость.
  const rebound = (joules: number, round: number, a: number, b: number) => { const p = Math.min(KINDS[a]!.firm!.dents, KINDS[b]!.firm!.dents), E = 1 / [a, b].reduce((q, k) => q + (1 - KINDS[k]!.firm!.thins ** 2) / KINDS[k]!.firm!.stiff, 0); return Math.min(1, Math.sqrt(1.2 * Math.PI * p * round / E / (4 * round * joules / Math.PI / p) ** 0.25)); };
  await check("удар", async () => { const w = world([thing(ballOf(0.1), [-0.5, 0, 0], { speed: [4, 0, 0], kind: 4 }), thing(brickOf([0.1, 0.35, 0.09]), [0, 0, 0])], [0, 0, 0]); const m = 7800 * 4 / 3 * Math.PI * 1e-3, M = 2650 * 8 * 0.1 * 0.35 * 0.09; await run(w, 30); const [a, b] = await read(w); say("удар: импульс", (m * a!.speed[0] + M * b!.speed[0]) / (m * 4), 1, 1e-3); say("удар: разошлись, доля скорости", (b!.speed[0] - a!.speed[0]) / 4, rebound(8 * m * M / (m + M), 0.1, 0, 0), 0.01); });
  for (const [h, kind] of [[0.2, 0], [1, 0], [5, 0], [1, 1]] as const) await check("отскок", async () => { const w = world([floor({ kind }), thing(ballOf(0.02), [0, h + 0.02, 0], { kind: 4 })]), v = Math.sqrt(2 * 9.81 * h), m = 7800 * 4 / 3 * Math.PI * 8e-6; let up = 0; for (let k = 0; k < 90 && up <= 0; k++) { await run(w, 1); const q = (await read(w))[1]!, y = q.speed[1]; up = y > 0 ? Math.sqrt(y * y + 2 * 9.81 * (q.at[1] - 0.02)) : 0; } say(`стальной шарик с ${h} м на ${kind ? "стекло" : "сталь"}: отскок, доля скорости`, up / v, rebound(m * v * v / 2, 0.02, 0, kind), 0.03); });
  // Тяжёлый шар о тонкое стекло. Рядом тот же удар, сосчитанный в лоб: место касания – пружина, стенка отъезжает со скоростью «сила на 8√(ρhD)».
  const shaken = (m: number, r: number, v: number, h: number) => {
    const { firm, packs } = KINDS[1]!, E = 1 / [1, 4].reduce((q, k) => q + (1 - KINDS[k]!.firm!.thins ** 2) / KINDS[k]!.firm!.stiff, 0), p = Math.min(firm!.dents, KINDS[4]!.firm!.dents), W = m * v * v / 2;
    const F = Math.min(4 / 3 * E * Math.sqrt(r) * (15 / 8 * W / E / Math.sqrt(r)) ** 0.6, Math.PI * p * Math.sqrt(4 * r * W / Math.PI / p)), k = F * F / 2 / W, Z = 8 * Math.sqrt(packs * h * firm!.stiff * h ** 3 / 12 / (1 - firm!.thins ** 2)), dt = Math.sqrt(m / k) / 1e4;
    let s = 0, u = v; for (let t = 0; t < 1e5 && s >= 0; t++) { s += (u - k * s / Z) * dt; u -= k * s / m * dt; } return Math.max(0, -u / v) * rebound(W, r, 4, 1);
  };
  for (const [r, v, h] of [[0.1, 4, 0.02], [0.02, 2, 0.02], [0.02, 4, 0.04], [0.1, 4, 0.5]] as const) await check("дрожь", async () => {
    const w = world([thing(brickOf([1, h / 2, 1]), [0, -h / 2, 0], { fixed: true, kind: 1 }), thing(ballOf(r), [0, r + 0.02, 0], { speed: [0, -v, 0], kind: 4 })], [0, 0, 0]); await run(w, 12);
    say(`стальной шар ${200 * r} см, ${v} м/с, о стекло ${100 * h} см: отскок, доля скорости`, (await read(w))[1]!.speed[1] / v, shaken(7800 * 4 / 3 * Math.PI * r ** 3, r, v, h), 0.03);
  });
  // Доска на двух опорах с грузом посередине: ломается там, где σ = 1,5·(F·(L – w/2) + ρgbhL²/2)/(b·h²) дошло до прочности.
  for (const [kind, name] of [[2, "гранит"], [1, "стекло"], [3, "лёд"]] as const) for (const part of [0.9, 1.1]) await check("доска", async () => {
    const L = 0.9, b = 0.1, h = kind === 3 ? 0.06 : 0.02, wide = 0.04, rho = KINDS[kind]!.packs, own = 0.75 * rho * 9.81 * L * L / h, F = (KINDS[kind]!.firm!.tears - own) * b * h * h / 1.5 / (L - wide / 2) * part, size = 0.05, heavy: Vec3 = [0, 0, 0];
    const w = world([floor(), ...[-1, 1].map(s => thing(brickOf([0.005, 0.1, 0.1]), [s * (L / 2 + 0.005), 0.1, 0], { fixed: true })), thing(brickOf([L / 2 + 0.05, h / 2, b / 2]), [0, 0.2 + h / 2, 0], { kind }), thing(brickOf([wide / 2, size, size]), [0, 0.2 + h + size, 0], { kind: 5 })], heavy, [...KINDS, { ...STEEL, packs: F / 9.81 / (wide * 4 * size * size) }]);
    // Тяжесть включаем плавно: груз, упавший на доску разом, нагрузил бы её вдвое.
    for (let t = 1; t <= 120; t++) { heavy[1] = -9.81 * t / 120; await run(w, 1); if (t % 4 === 0) await gpu.queue.onSubmittedWorkDone(); } await run(w, 60); const n = (await read(w)).filter(q => q.kind === kind).length; say(`доска, ${name}, груз ${(F / 9.81).toFixed(1)} кг – ${part} от предела: кусков`, part < 1 ? n : Math.min(n, 2), part < 1 ? 1 : 2, 0);
  });
  // Кубик между двумя бойками колется через их линию: σ = 0,7·F/A·(1 – ширина бойка на ширину кубика), Hiramatsu и Oka, 1965 (docs/core-crack.md). Под сплошной плитой распирать нечему.
  // Камень здесь слабый нарочно: груз остаётся посильным решателю.
  for (const [wide, half] of [[0.02, 0.05], [0.04, 0.08], [0.08, 0.08], [0.1, 0.05]] as const) await check("пресс", async () => {
    const tears = 3e4, plate = wide >= 2 * half, F = plate ? 2000 : tears * 4 * half * half / 0.7 / (1 - wide / 2 / half) * 1.3, weak: Substance = { ...GRANITE, firm: { ...GRANITE.firm!, tears, cracks: 1e-4 } }, heavy: Vec3 = [0, 0, 0], block = (y: number, more: Partial<Thing>) => thing(brickOf([wide / 2, 0.05, wide / 2]), [0, y, 0], more);
    const w = world([block(-half - 0.05005, { fixed: true }), thing(brickOf([half, half, half]), [0, 0, 0], { kind: 5 }), block(half + 0.05005, { kind: 6 })], heavy, [...KINDS, weak, { ...STEEL, packs: F / 9.81 / (wide * wide * 0.1) }]);
    let t = 0; for (let n = 1; t < 130 && n === 1; t++) { heavy[1] = -9.81 * t / 130; await run(w, 1); n = (await read(w)).filter(q => q.kind === 5).length; }
    if (plate) say(`пресс, сплошная плита, кубик ${200 * half} см: держит, доля пути`, t / 130, 1, 0); else say(`пресс, боёк ${100 * wide} см, кубик ${200 * half} см: лопнул при доле предела`, t / 100, 1, 0.1);
  });
  // Столб из сцены «Удар» и шар в 33 кг: сколько кусков, та же ли масса и импульс. Без тяжести и пола.
  for (const [kind, name] of [[3, "лёд"], [1, "стекло"], [2, "гранит"], [4, "сталь"]] as const) for (const v of [1, 3, 5, 8, 11]) await check("столб", async () => {
    const rho = KINDS[kind]!.packs, M = rho * 0.2 * 0.7 * 0.18, w = world([thing(ballOf(0.1), [0, 0.1, -0.4], { speed: [0, 0, v], kind: 4 }), thing(brickOf([0.1, 0.35, 0.09]), [0, 0, 0], { kind })], [0, 0, 0]);
    await run(w, 40); const all = await read(w), bits = all.slice(1), m = all[0]!.mass, sum = bits.reduce((s, q) => s + q.mass, 0), flows = all.reduce((s, q) => s + q.mass * q.speed[2], 0);
    out.push(`     столб, ${name}, ${v} м/с: кусков ${bits.length}, самый большой ${(100 * Math.max(...bits.map(q => q.mass)) / M).toFixed(0)} %, самый мелкий ${(1000 * Math.min(...bits.map(q => q.mass))).toFixed(0)} г, шар дальше ${all[0]!.speed[2].toFixed(2)} м/с, быстрее всех ${Math.max(...bits.map(q => len(q.speed))).toFixed(1)}`);
    // Каждый метр трещины даёт два метра новой поверхности. Платить за них может только то, что пропало из движения.
    const cracks = (await skin(w, kind) - 2 * (0.2 * 0.7 + 0.2 * 0.18 + 0.7 * 0.18)) / 2 * KINDS[kind]!.firm!.cracks, left = all.reduce((s, q) => s + q.mass * len(q.speed) ** 2 / 2, 0), lost = m * v * v / 2 - left;
    if (bits.length > 1) out.push(`${cracks <= lost ? "ok  " : "BAD "}   энергия: из движения ушло ${lost.toFixed(0)} Дж, трещины взяли ${cracks.toFixed(1)}`);
    // Ветвится трещина за счёт запаса изгиба: три опоры, прочность σ при таком ударе, U = σ²·V/18E. Каждая ветвь стоит в 11 раз дороже спокойной трещины (laws/crack.wgsl).
    if (v === 11 && kind !== 4) { const { tears, stiff, tires, cracks: price } = KINDS[kind]!.firm!, lasts = 5e-4, held = tears * (2 / lasts / Math.sqrt(2 / Math.PI / tires)) ** (1 / tires), stock = held ** 2 * 0.2 * 0.7 * 0.18 / 18 / stiff, one = 0.2 * 0.18 * price, forks = Math.max(0, cracks - one) * 11;
      say("  на ветви ушло, доля запаса изгиба", forks / stock, 0.5, 0.5); say("  стекло рассыпалось, остальное надвое", Number(bits.length > 10), Number(kind === 1), 0); }
    if (v <= 5 && kind === 1) say("  такой удар стекло держит: кусков", bits.length, 1, 0);
    // Осколки камня в среднем шестигранные с восемью-девятью углами: 6,63 и 8,93 (Domokos и другие, 2020).
    if (bits.length > 30) { const mean = (of: (q: State) => number) => bits.reduce((s, q) => s + of(q), 0) / bits.length; say("  граней у осколка", mean(q => q.faces), 6.63, 0.8); say("  углов у осколка", mean(q => q.corners), 8.93, 1.1); }
    if (v === 11) say("  раскололся с одного удара", Number(bits.length > 1), Number(kind !== 4), 0);
    say("  масса", sum / M, 1, 1e-4); say("  импульс", flows / (m * v), 1, 2e-3);
  });
  await check("быстрый", async () => { const w = world([thing(ballOf(0.03), [-3, 0.3, 0], { speed: [60, 0, 0], kind: 4 }), thing(brickOf([0.01, 1, 1]), [0, 0, 0], { fixed: true })], [0, 0, 0]); await run(w, 20); const [a] = await read(w); say("шарик 60 м/с и стекло 2 см: остался с той стороны, м", Math.max(a!.at[0], -0.04), -0.04, 0.002); });
  // Осколок между тяжёлым шаром и стеклом в 2 см: шар давит две секунды, осколок остаётся со своей стороны. Стенка широкая: шар катится по ней вбок и не должен дойти до края.
  for (let k = 0; k < 6; k++) await check("зажало", async () => { const w = world([thing(brickOf([0.01, 9, 9]), [0, 0, 0], { fixed: true, kind: 1 }), thing(brickOf([0.004 + 0.004 * k, 0.05, 0.03]), [-0.06, 0.01 * k, 0], { turn: [0.1 * k, 0.2, 0.3, 0.9].map(v => v / Math.hypot(0.1 * k, 0.2, 0.3, 0.9)) as [number, number, number, number] }), thing(ballOf(0.1), [-0.3, 0, 0.01], { speed: [11, 0, 0], kind: 4 })], [30, 0, 0]); await run(w, 120); const all = await read(w); say(`зажатый осколок ${k}: по ту сторону стекла`, all.filter(q => q.mass && q.at[0] > 0).length, 0, 0); });
  // Груды разные: одна могла улечься случайно. Шаров в них нет: стальной по стали катится почти вечно и толкал бы соседей.
  for (let pile = 0; pile < 8; pile++) await check("груда", async () => {
    const s = (k: number, n: number) => (((k + pile * 40) * 0.754877666 * n) % 1) * 2 - 1;
    const w = world([floor(), ...[[1, 0], [-1, 0], [0, 1], [0, -1]].map(([x, z]) => thing(brickOf(x ? [0.05, 0.5, 0.5] : [0.5, 0.5, 0.05]), [x! * 0.4, 0.5, z! * 0.4], { fixed: true })), ...Array.from({ length: 40 }, (_, k) => thing(brickOf([0.03 + 0.03 * Math.abs(s(k, 1)), 0.03, 0.05]), [0.2 * s(k, 1), 0.3 + k * 0.08, 0.2 * s(k, 2)]))]);
    await run(w, 600); const a = await read(w); await run(w, 120); const b = await read(w);
    say(`груда ${pile}: быстрее всех, мм/с`, 1000 * Math.max(...b.map(q => len(q.speed))), 0, 5); say(`груда ${pile}: кто-то сдвинулся за 2 с, мм`, 1000 * Math.max(...b.map((q, i) => Math.hypot(...q.at.map((v, k) => v - a[i]!.at[k]!)))), 0, 1);
    say(`груда ${pile}: вылетело за стенки`, b.filter((q, i) => i > 4 && (Math.abs(q.at[0]) > 0.4 || Math.abs(q.at[2]) > 0.4 || q.at[1] < 0)).length, 0, 0); w.free();
  });
  return out;
}
(globalThis as unknown as { bench: unknown }).bench = { tests };
