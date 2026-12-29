import { emitsOf } from "../../matter/looks";
import type { Substance } from "../../matter/substances";
import type { Grip, Hand, World } from "../../world/world";
import type { Units } from "./units";

export const PASSPORT_BYTES = 224 + 32 + 8 * 80 + 3 * 16;
/** Что меняется от кадра к кадру: длина шага, сколько времени идёт обмен, сколько частиц, рука и держатель. */
export interface Now { dt: number; lapse: number; time: number; count: number; warm: boolean; hand: Hand | null; hold: Grip | null; homes: number; /** Держит ли здесь кто-нибудь форму, см. layout.wgsl. */ firm: 0 | 1 | 2 }

/** Мир одной записью – так его видит каждая программа. Порядок чисел – в world/layout.wgsl. */
export function passport(world: World, units: Units, now: Now): ArrayBuffer {
  const raw = new ArrayBuffer(PASSPORT_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw), { hand, hold } = now;
  const of = (f: (m: Substance) => number) => world.kinds.reduce((s, m, k) => s + (world.pours[k] ? world.pours[k]! * f(m) : 0), 0);
  u.set([...world.cells, now.count]);
  f.set([...world.gravity, now.dt, world.size, world.rest, world.mesh ? 1 : 0, hand?.radius ?? 0], 4);
  if (hand) { f.set(hand.at, 12); f.set(hand.speed, 16); f.set([...hand.way, hand.force / units.density], 52); }
  f.set([units.density, world.outside, units.whole], 20); u[23] = world.kinds.length;
  world.pulls.forEach((p, i) => f.set([...p.at, p.strength], 24 + i * 4));
  f.set([of(m => m.tension), of(m => m.wets), now.time, now.warm ? 1 : 0], 40);
  f.set([world.outsideWarmth, now.lapse, world.dust, world.gap ? 1 : 0], 44);
  f.set([units.joule, units.sumKg, units.sumJoule, now.lapse * world.hurry], 48);
  world.kinds.forEach((k, i) => f.set([k.density, k.molar, k.melts, k.boils, k.fusion, k.vaporization, k.heatSolid, k.heatLiquid, k.heatGas, k.conductsSolid, k.conducts, k.conductsGas, k.swells, k.viscosity, k.loosens, emitsOf(k), k.volatile ?? 1, k.packs, k.grips], 56 + i * 20));
  f.set(world.air, 56 + 8 * 20);
  if (hold) f.set([...hold.at, hold.who + 1], 224);
  f.set(world.pulls.map(p => p.radius), 228); u.set([now.homes, now.firm], 232);
  return raw;
}
