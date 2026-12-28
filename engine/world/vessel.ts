import type { Vec3 } from "../math/vector";
import { EDGE, lookOf, type Look } from "../matter/looks";
import { GLASS, type Substance } from "../matter/substances";
import type { Box } from "./scene";
import { ROOM } from "./usual";

/** Что стоит в клетке: свободно, стенка, край мира. */
export const WALL = 1, OUTSIDE = 2;
/** Номера веществ, из которых сосуды. */
export const PANE = 2, BASE = 3;
/** Сосуд – слой клеток вокруг внутреннего места: бока стеклянные, дно – из base (не сказано – тоже стекло), верх открыт или закрыт. Выше края, если он ниже верха, и на around клеток вокруг – воздух комнаты. Ближняя стенка (z меньше) может быть ниже остальных: near. */
export function vessel(inner: Vec3, size: number, thick: number, top: "open" | "lid", base: Substance | null = null, brim = inner[1], around = 0, near = brim) {
  const cells: Vec3 = [inner[0] + 2 + 2 * around, inner[1] + 1 + (top === "lid" ? 1 : 0), inner[2] + 2 + 2 * around];
  const m = cells.map(c => c + 1) as Vec3, solid = new Uint32Array(m[0] * m[1] * m[2]), made = new Uint8Array(solid.length), heats = new Float32Array(solid.length).fill(ROOM);
  for (let z = 0; z < cells[2]; z++) for (let y = 0; y < cells[1]; y++) for (let x = 0; x < cells[0]; x++) {
    // Сколько клеток до внутреннего места вбок: 0 – внутри, 1 – стенка, больше – комната.
    const i = x + m[0] * (y + m[1] * z), off = Math.max(around + 1 - x, x - around - inner[0], around + 1 - z, z - around - inner[2], 0);
    const edge = z <= around ? near : brim, rim = !x || !z || x === cells[0] - 1 || z === cells[2] - 1;
    if ((rim && (off > 1 || y > edge)) || (off > 1 && !y)) solid[i] = OUTSIDE;
    else if ((off === 1 && y <= edge) || (off <= 1 && (!y || (top === "lid" && y === cells[1] - 1)))) { solid[i] = WALL; made[i] = !y && base ? BASE : PANE; }
    else if (y === cells[1] - 1) solid[i] = OUTSIDE;
  }
  // Рисуем стекло его настоящей толщины, прижатым к внутреннему месту.
  const a = size * (around + 1), b = size, [x, , z] = inner.map(c => c * size) as Vec3, y = brim * size, low = near * size, t = Math.max(thick, 0.002);
  const pane = (min: Vec3, max: Vec3, look: Look = lookOf(GLASS)): Box => ({ look, min: [min[0] + a, min[1] + b, min[2] + a], max: [max[0] + a, max[1] + b, max[2] + a] });
  const boxes = [
    pane([-t, 0, -t], [0, y, z + t]), pane([x, 0, -t], [x + t, y, z + t]), pane([0, 0, -t], [x, low, 0]), pane([0, 0, z], [x, y, z + t]),
    pane([-t, -t, -t], [x + t, 0, z + t], lookOf(base ?? GLASS)), ...(top === "lid" ? [pane([-t, y, -t], [x + t, y + t, z + t])] : []),
    ...rim([x, y, z], t, !base, low).map(e => pane(e.min, e.max, e.look)),
  ];
  return { cells, solid, made, heats, boxes };
}
/** Торцы стекла: по ним глаз видит сосуд. */
export function rim(size: Vec3, t: number, under: boolean, low = size[1]): Box[] {
  const [x, y, z] = size, e = Math.min(t, 0.006), out: Box[] = [];
  for (const a of [-e, x]) for (const b of [-e, z]) out.push({ look: EDGE, min: [a, 0, b], max: [a + e, y, b + e] });
  for (const h of under ? [-e, y] : [y]) {
    for (const b of [-e, z]) { const at = b < 0 && h > 0 ? low : h; out.push({ look: EDGE, min: [-e, at, b], max: [x + e, at + e, b + e] }); }
    for (const a of [-e, x]) out.push({ look: EDGE, min: [a, h, -e], max: [a + e, h + e, z + e] });
  }
  return out;
}

/** Пол комнаты чуть ниже сосуда, м. */
export const GROUND = -0.012;

