import { spreadsOf } from "../laws/flow";
import type { Vec3 } from "../math/vector";
import { AIR, DYED, GLASS } from "../matter/substances";
import type { Box, Scene } from "./scene";
import { bricks, dig, passages } from "./passages";
import { tap } from "./shapes";
import { airOf, PER_CELL, ROOM, EARTH, usual } from "./usual";
import { lookOf, PAINT } from "../matter/looks";
import { GROUND, OUTSIDE, PANE, WALL } from "./vessel";

/** Стоячий лабиринт 8 × 8 ходов. Кран в левом верхнем ходе, выход один: справа сверху в открытый лоток. */
export function maze(seed: number): Scene {
  const N = 8, P = 4, size = 0.05, tray = 7, exit = N - 2;
  const cells: Vec3 = [N * P + 1 + tray, N * P + 1, 7];
  const open = passages(cells[0], cells[1], N, P, seed, [0, N - 1]);
  dig(open, N * P, N * P + 1, exit * P + 1, exit * P + P);
  dig(open, N * P + 1, cells[0], 1, cells[1]);
  const deep = (cells[2] - 1) * size, near = size, m: Vec3 = [cells[0] + 1, cells[1] + 1, cells[2] + 1];
  const solid = new Uint32Array(m[0] * m[1] * m[2]), made = new Uint8Array(solid.length), heats = new Float32Array(solid.length).fill(ROOM);
  const boxes: Box[] = [near - 0.006, deep].map((z): Box => ({ look: lookOf(GLASS), min: [0, 0, z], max: [cells[0] * size, cells[1] * size, z + 0.006] }));
  for (let y = 0; y < cells[1]; y++) for (let x = 0; x < cells[0]; x++) {
    const kind = !open[y]![x] ? WALL : y === cells[1] - 1 ? OUTSIDE : 0;
    for (let z = 0; z < cells[2]; z++) {
      const i = x + m[0] * (y + m[1] * z), pane = !z || z === cells[2] - 1;
      solid[i] = pane ? WALL : kind; if (solid[i] === WALL) made[i] = PANE;
    }
  }
  for (const { low: [x, y], high: [X, Y] } of bricks(open)) boxes.push({ look: PAINT, min: [x * size, y * size, near], max: [X * size, Y * size, deep] });
  const capacity = 15000, jet = tap([2.5 * size, (N * P - 0.05) * size, (near + deep) / 2], { radius: 0.065, speed: 2.1 }, size);
  const kinds = [DYED, AIR, GLASS];
  return {
    ...usual(), name: "Лабиринт", kinds, air: airOf(kinds), pours: [1, 0, 0], warmth: ROOM, cells, size, solid, made, heats, thick: [0, 0, size], gravity: [0, -EARTH, 0], rest: PER_CELL, topSpeed: 5, sweeps: 46, capacity, boxes, floor: GROUND,
    look: [cells[0] * size / 2, (N * P + 1) * size / 2, deep / 2], distance: 2.9, turn: 0.22, tilt: 0.1,
    start: () => new Float32Array(0),
    pour: (f, g) => ({ ...jet(f, g), warmth: ROOM }),
  };
}
