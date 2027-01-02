import { emitsOf } from "../../matter/looks";
import type { Substance } from "../../matter/substances";
import { PUFFS, type Hand, type Puff, type World } from "../../world/world";
import type { Units } from "./units";

/** Чисел в паспорте одного вещества и где кончаются все восемь. */
const KIND = 28, AFTER = 56 + 8 * KIND;
export const PASSPORT_BYTES = 4 * (AFTER + 8 + 12 + 4 * 12);
/** Что меняется от кадра к кадру: длина шага, сколько времени идёт обмен, сколько частиц и рука. */
export interface Now { dt: number; lapse: number; time: number; count: number; warm: boolean; hand: Hand | null; homes: number; /** Бывают ли здесь тела. */ bodies: boolean; puffs: readonly Puff[] }

/** Край лужи на стенке, Н/м (Юнг; Furmidge, 1962). Натяжение тянет его внутрь на σ(1 − cos θ), а угол у стоящего края – любой от отступающего до наступающего: отсюда середина и запас в обе стороны. */
function edgeOf({ tension, wets, leaves }: Substance): [number, number] {
  const a = Math.cos(wets * Math.PI / 180), r = Math.cos(leaves * Math.PI / 180); return [tension * (1 - (a + r) / 2), tension * (r - a) / 2];
}

/** Сумма долей клеток источника: сколько его приходится на каждую, считает puff.wgsl тем же законом. */
function sharesOf({ at, radius }: Puff, size: number): number {
  const from = at.map(v => Math.floor((v - radius) / size)), to = at.map(v => Math.floor((v + radius) / size)); let all = 0;
  for (let x = from[0]!; x <= to[0]!; x++) for (let y = from[1]!; y <= to[1]!; y++) for (let z = from[2]!; z <= to[2]!; z++) all += Math.max(0, 1 - [x, y, z].reduce((s, c, a) => s + (((c + 0.5) * size - at[a]!) / radius) ** 2, 0));
  return Math.max(all, 1e-6);
}

/** Дует ли в этом мире ветер. */
export const blows = (world: World) => world.outside > 0 && world.wind.some(v => v !== 0);
/** Мир одной записью – так его видит каждая программа. Порядок чисел – в world/layout.wgsl. */
export function passport(world: World, units: Units, now: Now): ArrayBuffer {
  const raw = new ArrayBuffer(PASSPORT_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw), { hand } = now;
  const of = (f: (m: Substance) => number) => world.kinds.reduce((s, m, k) => s + (world.pours[k] ? world.pours[k]! * f(m) : 0), 0);
  u.set([...world.cells, now.count]);
  f.set([...world.gravity, now.dt, world.size, world.rest, world.mesh ? 1 : 0, hand?.radius ?? 0], 4);
  if (hand) { f.set(hand.at, 12); f.set(hand.speed, 16); f.set([...hand.way, hand.force / units.density], 52); }
  f.set([units.density, world.outside, units.whole], 20); u[23] = world.kinds.length;
  world.pulls.forEach((p, i) => f.set([...p.at, p.strength], 24 + i * 4));
  f.set([of(m => m.tension), 0, now.time, now.warm ? 1 : 0], 40);
  f.set([world.outsideWarmth, now.lapse, world.dust, world.gap ? 1 : 0], 44);
  f.set([units.joule, units.sumKg, units.sumJoule, now.lapse * world.hurry], 48);
  world.kinds.forEach((k, i) => f.set([k.density, k.molar, k.melts, k.boils, k.fusion, k.vaporization, k.heatSolid, k.heatLiquid, k.heatGas, k.conductsSolid, k.conducts, k.conductsGas, k.swells, k.viscosity, k.loosens, emitsOf(k), k.volatile ?? 1, k.packs, ...edgeOf(k), k.tension, k.oily ? 1 : 0, k.floats?.speck ?? 0, k.floats?.grit ?? 0, k.floats?.bead ?? k.floats?.speck ?? 0], 56 + i * KIND));
  f.set(world.air, AFTER);
  f.set(world.pulls.map(p => p.radius), AFTER + 8); f.set([...world.wind, blows(world) ? 1 : 0], AFTER + 12); u.set([now.homes, now.bodies ? 1 : 0], AFTER + 16);
  now.puffs.slice(0, PUFFS).forEach((p, i, all) => f.set([...p.at, p.radius, ...p.speed, p.warmth, p.made, p.rate, 1 / sharesOf(p, world.size), i ? 0 : all.length], AFTER + 20 + i * 12));
  return raw;
}
