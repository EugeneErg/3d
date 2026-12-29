// Твёрдые тела против известных ответов: собирается в отдельную страницу, см. scripts/build-tests.mjs.
import { ballOf, brickOf, type Solid } from "../body/solid";
import type { Vec3 } from "../math/vector";
import { Bodies } from "../ways/gpu/bodies/bodies";
import { BodyPipes } from "../ways/gpu/bodies/pipes";
import { RECORD } from "../ways/gpu/bodies/store";
import type { Thing } from "../world/yard";

type State = { at: Vec3; turn: number[]; speed: Vec3; spin: Vec3; alive: number };
async function tests(): Promise<string[]> {
  const adapter = await navigator.gpu.requestAdapter({ powerPreference: "high-performance" }), gpu = await adapter!.requestDevice(), out: string[] = [], pipes = new BodyPipes(gpu);
  gpu.addEventListener("uncapturederror", e => out.push(`BAD  видеокарта: ${(e as GPUUncapturedErrorEvent).error.message.slice(0, 600)}`)); gpu.addEventListener("broken", e => out.push(`BAD  программа: ${JSON.stringify((e as CustomEvent).detail).slice(0, 900)}`));
  const say = (name: string, value: number, want: number, off: number) => out.push(`${Math.abs(value - want) <= off ? "ok  " : "BAD "} ${name}: ${value.toPrecision(4)} (надо ${want.toPrecision(4)} ± ${off})`);
  const thing = (solid: Solid, at: Vec3, more: Partial<Thing> = {}): Thing => ({ solid, kind: 0, density: 2650, grips: 0.5, at, ...more });
  const floor = (more: Partial<Thing> = {}) => thing(brickOf([4, 0.5, 4]), [0, -0.5, 0], { fixed: true, ...more });
  const world = (things: Thing[], gravity: Vec3 = [0, -9.81, 0]) => { const w = new Bodies(gpu, pipes, 64, { gravity, pulls: [] }); for (const t of things) w.add(t); return w; };
  const run = async (w: Bodies, frames: number) => { for (let k = 0; k < frames; k++) { const e = gpu.createCommandEncoder(); w.frame(e); gpu.queue.submit([e.finish()]); if (k % 8 === 7) await gpu.queue.onSubmittedWorkDone(); } };
  const read = async (w: Bodies): Promise<State[]> => {
    const size = w.count * RECORD * 4, b = gpu.createBuffer({ size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder(); e.copyBufferToBuffer(w.body, 0, b, 0, size); gpu.queue.submit([e.finish()]); await b.mapAsync(GPUMapMode.READ);
    const f = new Float32Array(b.getMappedRange().slice(0)), u = new Uint32Array(f.buffer); b.destroy(); return Array.from({ length: w.count }, (_, i) => { const o = i * RECORD, v = (k: number) => [f[o + k]!, f[o + k + 1]!, f[o + k + 2]!] as Vec3; return { at: v(0), turn: [...f.slice(o + 4, o + 8)], speed: v(8), spin: v(12), alive: u[o + 31]! }; });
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
  await check("удар", async () => { const w = world([thing(ballOf(0.1), [-0.5, 0, 0], { speed: [4, 0, 0], density: 7850 }), thing(brickOf([0.1, 0.35, 0.09]), [0, 0, 0])], [0, 0, 0]); const m = 7850 * 4 / 3 * Math.PI * 1e-3, M = 2650 * 8 * 0.1 * 0.35 * 0.09; await run(w, 30); const [a, b] = await read(w); say("удар без отскока: импульс", (m * a!.speed[0] + M * b!.speed[0]) / (m * 4), 1, 1e-3); say("удар: вместе, м/с", b!.speed[0], m * 4 / (m + M), 0.02); });
  await check("быстрый", async () => { const w = world([thing(ballOf(0.03), [-3, 0.3, 0], { speed: [60, 0, 0], density: 7850 }), thing(brickOf([0.01, 1, 1]), [0, 0, 0], { fixed: true })], [0, 0, 0]); await run(w, 20); const [a] = await read(w); say("шарик 60 м/с и стекло 2 см: остался с той стороны, м", a!.at[0], -0.04, 0.002); });
  // Груды разные: одна могла улечься случайно. Шары не в счёт: катиться им ничто не мешает.
  for (let pile = 0; pile < 8; pile++) await check("груда", async () => {
    const s = (k: number, n: number) => (((k + pile * 40) * 0.754877666 * n) % 1) * 2 - 1, isBall = (i: number) => i > 4 && (i - 5) % 4 === 0;
    const w = world([floor(), ...[[1, 0], [-1, 0], [0, 1], [0, -1]].map(([x, z]) => thing(brickOf(x ? [0.05, 0.5, 0.5] : [0.5, 0.5, 0.05]), [x! * 0.4, 0.5, z! * 0.4], { fixed: true })), ...Array.from({ length: 40 }, (_, k) => thing(k % 4 ? brickOf([0.03 + 0.03 * Math.abs(s(k, 1)), 0.03, 0.05]) : ballOf(0.04), [0.2 * s(k, 1), 0.3 + k * 0.08, 0.2 * s(k, 2)]))]);
    await run(w, 600); const a = await read(w); await run(w, 120); const b = await read(w);
    say(`груда ${pile}: быстрее всех, мм/с`, 1000 * Math.max(...b.map((q, i) => isBall(i) ? 0 : len(q.speed))), 0, 5); say(`груда ${pile}: кто-то сдвинулся за 2 с, мм`, 1000 * Math.max(...b.map((q, i) => isBall(i) ? 0 : Math.hypot(...q.at.map((v, k) => v - a[i]!.at[k]!)))), 0, 1);
    say(`груда ${pile}: вылетело за стенки`, b.filter((q, i) => i > 4 && (Math.abs(q.at[0]) > 0.4 || Math.abs(q.at[2]) > 0.4 || q.at[1] < 0)).length, 0, 0); w.free();
  });
  return out;
}
(globalThis as unknown as { bench: unknown }).bench = { tests };
