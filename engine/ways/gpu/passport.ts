import { emitsOf } from "../../matter/looks";
import type { Substance } from "../../matter/substances";
import type { Hand, World } from "../../world/world";
import type { Units } from "./units";

export const PASSPORT_BYTES = 224 + 32 + 8 * 96 + 3 * 16;
/** Что меняется от кадра к кадру: длина шага, сколько времени идёт обмен, сколько частиц и рука. */
export interface Now { dt: number; lapse: number; time: number; count: number; warm: boolean; hand: Hand | null; homes: number; /** Бывают ли здесь тела. */ bodies: boolean }

/** Край лужи на стенке, Н/м (Юнг; Furmidge, 1962). Натяжение тянет его внутрь на σ(1 − cos θ), а угол у стоящего края – любой от отступающего до наступающего: отсюда середина и запас в обе стороны. */
function edgeOf({ tension, wets, leaves }: Substance): [number, number] {
  const a = Math.cos(wets * Math.PI / 180), r = Math.cos(leaves * Math.PI / 180); return [tension * (1 - (a + r) / 2), tension * (r - a) / 2];
}

/** Дует ли в этом мире ветер. */
export const blows = (world: World) => world.outside > 0 && world.wind.some(v => v !== 0);
/** Сыпучее ли то, что насыпано. */
export const loose = (world: World) => world.kinds.some((m, k) => world.pours[k]! > 0 && !!m.heaps);
/** Мир одной записью – так его видит каждая программа. Порядок чисел – в world/layout.wgsl. */
export function passport(world: World, units: Units, now: Now): ArrayBuffer {
  const raw = new ArrayBuffer(PASSPORT_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw), { hand } = now;
  const of = (f: (m: Substance) => number) => world.kinds.reduce((s, m, k) => s + (world.pours[k] ? world.pours[k]! * f(m) : 0), 0);
  u.set([...world.cells, now.count]);
  f.set([...world.gravity, now.dt, world.size, world.rest, world.mesh ? 1 : 0, hand?.radius ?? 0], 4);
  if (hand) { f.set(hand.at, 12); f.set(hand.speed, 16); f.set([...hand.way, hand.force / units.density], 52); }
  f.set([units.density, world.outside, units.whole], 20); u[23] = world.kinds.length;
  world.pulls.forEach((p, i) => f.set([...p.at, p.strength], 24 + i * 4));
  f.set([of(m => m.tension), loose(world) ? 1 : 0, now.time, now.warm ? 1 : 0], 40);
  f.set([world.outsideWarmth, now.lapse, world.dust, world.gap ? 1 : 0], 44);
  f.set([units.joule, units.sumKg, units.sumJoule, now.lapse * world.hurry], 48);
  world.kinds.forEach((k, i) => f.set([k.density, k.molar, k.melts, k.boils, k.fusion, k.vaporization, k.heatSolid, k.heatLiquid, k.heatGas, k.conductsSolid, k.conducts, k.conductsGas, k.swells, k.viscosity, k.loosens, emitsOf(k), k.volatile ?? 1, k.packs, ...edgeOf(k), k.tension, k.oily ? 1 : 0, k.heaps ?? 0, k.slides ?? 0], 56 + i * 24));
  f.set(world.air, 56 + 8 * 24);
  f.set(world.pulls.map(p => p.radius), 256); f.set([...world.wind, blows(world) ? 1 : 0], 260); u.set([now.homes, now.bodies ? 1 : 0], 264);
  return raw;
}
