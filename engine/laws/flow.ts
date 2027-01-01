import type { Substance } from "../matter/substances";
import { MOLAR_GAS } from "./nature";

/** Вязкость при температуре t, Па·с. То же, что viscosityAt в change.wgsl. */
export const viscosityOf = (m: Substance, t: number) => m.viscosity * Math.exp(Math.min(m.loosens / MOLAR_GAS * (1 / t - 1 / m.boils), 20));
/** Она же на плотность, м²/с: сколько движения проходит за слой. */
export const spreadsOf = (m: Substance, t: number) => viscosityOf(m, t) / m.density;
/**
 * С какой скоростью жидкость выходит из носика радиусом radius под столбом head высотой, м/с: толкает её же вес, держит трение о носик такой же длины.
 * v²/2 + 8νv·head/r² = g·head (Бернулли и Пуазёйль). Вода разгоняется почти свободно, мёд ползёт.
 */
export function spoutOf(m: Substance, t: number, radius: number, head: number, pull: number): number {
  const drag = 8 * spreadsOf(m, t) * head / radius ** 2; return Math.sqrt(drag ** 2 + 2 * pull * head) - drag;
}

/** Ускорение сплошной струи при скорости speed, м/с²; own – вязкость на плотность. То же, что stretched в motion.wgsl, там и откуда. */
const stretched = (speed: number, own: number, g: number) => { const u = speed / Math.cbrt(own * g), w = (0.669 * u) ** 1.147; return 2 * g / (1 + Math.sqrt(1 + 4 * (1.5 + 6 * w) / ((1 + w) * u ** 3))); };
/** Что стало со струёй через time секунд после носика: на сколько упала, с какой скоростью летит, во сколько раз сузилась и как быстро сужается, долей в секунду. */
export function fallen(speed: number, own: number, g: number, time: number): { drop: number; speed: number; narrow: number; shrinks: number } {
  const steps = 8, dt = time / steps; let v = speed, drop = 0;
  for (let k = 0; k < steps; k++) { const half = v + stretched(v, own, g) * dt / 2; drop += half * dt; v += stretched(half, own, g) * dt; }
  return { drop, speed: v, narrow: Math.sqrt(speed / v), shrinks: stretched(v, own, g) / v / 2 };
}
