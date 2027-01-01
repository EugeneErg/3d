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
