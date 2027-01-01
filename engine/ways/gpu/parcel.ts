import { denseHeat } from "../../matter/heat";
import { spanOf } from "../../matter/substances";
import { JET, MIX, PART, RIDES } from "../../world/records";
import type { Drops, World } from "../../world/world";

/** Движение частицы: по каждой оси скорость и как она меняется вокруг. */
export const ROWS = 12;
/** Место тепла в смеси и в счёте. */
export const HEAT = 8;

/** Порция вещества, разложенная по полкам частиц. */
export interface Parcel { place: Float32Array<ArrayBuffer>; motion: Float32Array<ArrayBuffer>; mixes: Float32Array<ArrayBuffer>; /** Сколько в ней каждого вещества и, последним, тепла. */ holds: number[] }

/** Раскладывает первые n частиц порции. */
export function parcel({ drops, warmth, made, bulks, jet }: Drops, n: number, world: World): Parcel {
  const { kinds, size, rest } = world, pours = made === undefined ? world.pours : kinds.map((_, k) => k === made ? 1 : 0), whole = size ** 3 / rest;
  // Частицы любого вещества занимают одно место, поэтому тяжёлое весит больше, а горячее меньше.
  const heavy = 1 / kinds.reduce((v, m, k) => v + pours[k]! * spanOf(m, warmth), 0), heat = kinds.reduce((s, m, k) => s + pours[k]! * denseHeat(m, warmth), 0);
  const place = new Float32Array(n * 4), motion = new Float32Array(n * ROWS), mixes = new Float32Array(n * MIX); let all = 0;
  for (let p = 0; p < n; p++) {
    const bulk = bulks ? bulks[p]! : whole, kg = bulk * heavy; all += kg;
    for (let c = 0; c < 3; c++) { place[p * 4 + c] = drops[p * 6 + c]!; motion[p * ROWS + c * 4] = drops[p * 6 + 3 + c]!; }
    pours.forEach((part, k) => { mixes[p * MIX + k] = kg * part; }); mixes[p * MIX + HEAT] = heat * kg; mixes[p * MIX + PART] = bulk / whole; if (bulks) mixes[p * MIX + RIDES] = 1; if (!jet) continue;
    // В струе на месте наклонов: насколько частица в стороне от оси и какого радиуса струя; −1 – она ещё в кране (strand).
    mixes[p * MIX + JET] = jet.every; for (let c = 0; c < 3; c++) motion[p * ROWS + 1 + c] = drops[p * 6 + c]! - jet.at[c]!; motion[p * ROWS + 6] = jet.radius; motion[p * ROWS + 7] = -1;
  }
  const holds = new Array<number>(9).fill(0); pours.forEach((part, k) => { holds[k] = all * part; }); holds[HEAT] = heat * all;
  return { place, motion, mixes, holds };
}
