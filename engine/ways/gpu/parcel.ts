import { denseHeat } from "../../matter/heat";
import { spanOf } from "../../matter/substances";
import { FACET, FORM, KIN, MIX, PART } from "../../world/records";
import type { Drops, World } from "../../world/world";

/** Движение частицы: по каждой оси скорость и как она меняется вокруг. */
export const ROWS = 12;
/** Место тепла в смеси и в счёте. */
export const HEAT = 8;

/** Порция вещества, разложенная по полкам частиц. */
export interface Parcel { n: number; firm: boolean; place: Float32Array<ArrayBuffer>; motion: Float32Array<ArrayBuffer>; mixes: Float32Array<ArrayBuffer>; /** Для твёрдого: грани и места частиц в теле. */ facets: Float32Array<ArrayBuffer> | null; /** Сколько в ней каждого вещества и, последним, тепла. */ holds: number[] }

/** Раскладывает первые n частиц порции. kin – номер куска, если она твёрдая. */
export function parcel({ drops, warmth, made, faces }: Drops, n: number, world: World, kin: number): Parcel {
  const { kinds, size, rest } = world, pours = made === undefined ? world.pours : kinds.map((_, k) => k === made ? 1 : 0);
  // Частицы любого вещества занимают одно место, поэтому тяжёлое весит больше, а горячее меньше.
  const kg = size ** 3 / rest / kinds.reduce((v, m, k) => v + pours[k]! * spanOf(m, warmth), 0), firm = kinds.some((m, k) => pours[k]! > 0 && warmth < m.melts);
  const heat = kg * kinds.reduce((s, m, k) => s + pours[k]! * denseHeat(m, warmth), 0);
  const place = new Float32Array(n * 4), motion = new Float32Array(n * ROWS), mixes = new Float32Array(n * MIX), facets = firm ? new Float32Array(n * FACET * 4) : null;
  for (let p = 0; p < n; p++) {
    for (let c = 0; c < 3; c++) { place[p * 4 + c] = drops[p * 6 + c]!; motion[p * ROWS + c * 4] = drops[p * 6 + 3 + c]!; }
    pours.forEach((part, k) => { mixes[p * MIX + k] = kg * part; }); mixes[p * MIX + HEAT] = heat; mixes[p * MIX + FORM] = firm ? 1 : 0; mixes[p * MIX + PART] = 1; if (firm) mixes[p * MIX + KIN] = -kin;
    if (facets) { const f = p * FACET * 4; if (faces) facets.set(faces.subarray(p * 4, p * 4 + 4), f); facets.set(drops.subarray(p * 6, p * 6 + 3), f + 4); facets[f + 11] = 1; }
  }
  const holds = new Array<number>(9).fill(0); pours.forEach((part, k) => { holds[k] = kg * part * n; }); holds[HEAT] = heat * n;
  return { n, firm, place, motion, mixes, facets, holds };
}
