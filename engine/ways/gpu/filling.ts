import { denseHeat, gasHeat } from "../../matter/heat";
import { ATMOSPHERE, MOLAR_GAS } from "../../laws/nature";
import { spanOf } from "../../matter/substances";
import { CELL } from "../../world/records";
import type { World } from "../../world/world";
import { HEAT } from "./parcel";

/** Чем клетки заполнены с самого начала: газ там, где нет ни стенки, ни жидкости; стенки – своим веществом. По полкам: что стоит, что лежит, какой температуры. */
export function filling(world: World): { places: Float32Array<ArrayBuffer>; body: Float32Array<ArrayBuffer>; feel: Float32Array<ArrayBuffer> } {
  const { cells, size, kinds } = world, nodes = (cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1);
  const start = world.start(), taken = new Set<number>();
  for (const drops of [start, ...world.puts.map(d => d.drops)]) for (let p = 0; p < drops.length; p += 6) {
    const [i, j, k] = [0, 1, 2].map(a => Math.min(cells[a]! - 1, Math.floor(drops[p + a]! / size)));
    taken.add(i! + (cells[0] + 1) * (j! + (cells[1] + 1) * k!));
  }
  const places = new Float32Array(nodes * 4), body = new Float32Array(nodes * CELL), feel = new Float32Array(nodes * 4);
  const moles = world.outside * ATMOSPHERE * size ** 3 / (MOLAR_GAS * world.outsideWarmth);
  world.solid.forEach((k, i) => {
    const inside = i % (cells[0] + 1) < cells[0] && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) < cells[1] && i < (cells[0] + 1) * (cells[1] + 1) * cells[2];
    places[i * 4] = k;
    if (!inside) return;
    if (k === 1) {
      const n = world.made[i]!, m = kinds[n]!, thick = world.thick[n]!, base = world.stove > 0 && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) === 0;
      const t = world.heats[i]!, kg = size * size * thick / spanOf(m, t);
      places[i * 4 + 1] = base ? world.stove : 0; places[i * 4 + 3] = thick; feel[i * 4] = t;
      body[i * CELL + n] = kg; body[i * CELL + HEAT] = kg * denseHeat(m, t);
    } else if (!taken.has(i)) {
      world.air.forEach((part, n) => { const kg = moles * part * kinds[n]!.molar; body[i * CELL + n] = kg; body[i * CELL + HEAT]! += kg * gasHeat(kinds[n]!, world.outsideWarmth); });
      feel[i * 4] = world.outsideWarmth;
    } else feel[i * 4] = world.warmth;
  });
  return { places, body, feel };
}
