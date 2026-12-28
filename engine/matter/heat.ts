import type { Substance } from "./substances";

/** Теплота килограмма от общего нуля – твёрдого при плавлении. То же, что в laws/matter.wgsl. */
export const denseHeat = (m: Substance, t: number) => t < m.melts ? m.heatSolid * (t - m.melts) : m.fusion + m.heatLiquid * (t - m.melts);
export const gasHeat = (m: Substance, t: number) => m.fusion + m.heatLiquid * (m.boils - m.melts) + m.vaporization + m.heatGas * (t - m.boils);
/** Температура смеси, у которой kg[k] – массы, а последнее, восьмое, число – тепло. То же, что denseWarmth. */
export function warmthOf(kinds: Substance[], mix: number[]): number {
  let lo = 1, hi = 6000;
  for (let n = 0; n < 40; n++) { const t = (lo + hi) / 2; if (kinds.reduce((s, m, k) => s + mix[k]! * denseHeat(m, t), 0) > mix[8]!) hi = t; else lo = t; }
  return lo;
}
