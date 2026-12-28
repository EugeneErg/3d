import { AIR, ALUMINIUM, GLASS, WATER, type Substance } from "../matter/substances";
import { airOf, PER_CELL, PLAIN, type Drops, type Scene, type Tool, type Vec3 } from "./scene";
import { ball, block, brick, dice } from "./shapes";
import { floor, PANE, ROOM, vessel } from "./vessel";

/** Кусок: из чего, какой формы, где середина (от угла сосуда) и какой он температуры, К. */
export interface Body { stuff: Substance; half?: Vec3; radius?: number; at: Vec3; warmth?: number }
/** Сцена словами: сосуд, вода в нём, куски и чем можно вмешаться. Размеры в метрах, физики здесь нет. */
export interface Recipe {
  name: string; hint: string; vessel: Vec3; cell: number;
  /** Вода: глубина и температура. */
  water?: { depth: number; warmth: number };
  bodies?: Body[]; tools?: Tool[];
  hurry?: number;
  /** Сколько литров ещё поместится сверх того, что есть. */
  spare: number;
}


/** Воздух вокруг сосуда и над краем, клеток. */
const AROUND = 3, ABOVE = 6;

/** Собирает сцену по рецепту. */
export function cook({ name, hint, vessel: inside, cell: size, water, bodies = [], tools = [], hurry = 1, spare }: Recipe): Scene {
  const inner = inside.map(v => Math.round(v / size)) as Vec3, brim = inner[1], edge = (AROUND + 1) * size, thick = 0.006;
  const { cells, solid, made, heats, boxes } = vessel([inner[0], brim + ABOVE, inner[2]], size, thick, "open", PANE, brim, AROUND);
  const kinds = [...new Set([WATER, AIR, GLASS, ALUMINIUM, ...bodies.map(b => b.stuff), ...tools.flatMap(t => t.kind === "air" ? [] : [t.stuff])])];
  // Края куска – на полуклетках: столько занимает частица.
  const grid = (v: number) => Math.round(v * 2 / size) * size / 2, spot = (v: Vec3): Vec3 => [v[0] + edge, v[1] + size, v[2] + edge];
  const lay = ({ stuff, half, radius, at, warmth = ROOM }: Body): Drops => ({
    warmth, made: kinds.indexOf(stuff),
    ...(half ? brick(spot(at).map((v, a) => grid(v - half[a]!)) as Vec3, spot(at).map((v, a) => grid(v + half[a]!)) as Vec3, size) : ball(spot(at), radius!, size)),
  });
  const puts = bodies.map(lay), wide = inner.map(c => c * size) as Vec3;
  // Воды нет там, где уже стоит кусок.
  const taken = new Set<number>(), key = (d: Float32Array, p: number) => [0, 1, 2].reduce((n, a) => n * 4096 + Math.floor(d[p + a]! * 2 / size), 0);
  for (const { drops } of puts) for (let p = 0; p < drops.length; p += 6) taken.add(key(drops, p));
  const all = water ? block([edge, size, edge], [edge + wide[0], size + water.depth, edge + wide[2]], size, [0, 0, 0], dice(5)) : new Float32Array(0), fill: number[] = [];
  for (let p = 0; p < all.length; p += 6) if (!taken.has(key(all, p))) for (let k = 0; k < 6; k++) fill.push(all[p + k]!);
  const start = new Float32Array(fill), more = Math.ceil(spare / 1000 * PER_CELL / size ** 3), far = Math.max(...wide);
  // Быстрее всего здесь то, что бросили или пустили струёй с самого верха.
  const fast = Math.max(0, ...tools.map(t => t.kind === "air" ? 0 : t.speed)), high = (brim + ABOVE) * size;
  return {
    ...PLAIN, name, hint, hurry, tools, reach: { low: [edge, size, edge], high: [edge + wide[0], (cells[1] - 1) * size, edge + wide[2]] }, kinds, air: airOf(kinds), pours: kinds.map((_, k) => k ? 0 : 1), thick: kinds.map((_, k) => k === PANE ? thick : 0), warmth: water?.warmth ?? ROOM,
    cells, size, solid, made, heats, gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: Math.sqrt(fast ** 2 + 2 * 9.81 * high), sweeps: 40, stiff: true, puts,
    capacity: (start.length + puts.reduce((n, d) => n + d.drops.length, 0)) / 6 + more, start: () => start, pour: () => null,
    boxes: [floor(cells[0] * size, cells[2] * size), ...boxes], look: [edge + wide[0] / 2, wide[1] * 0.4, edge + wide[2] / 2], distance: far * 2.1, turn: 0.4, tilt: 0.35,
  };
}
