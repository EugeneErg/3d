import { WATER, type Substance } from "../matter/substances";

export type Vec3 = [number, number, number];
export interface Box { min: Vec3; max: Vec3; kind: "wall" | "edge" | "floor" }

/** Что дано с самого начала: место, стенки, жидкость. Как считать, сцена не знает. */
export interface Scene {
  name: string;
  cells: Vec3; size: number; solid: Uint32Array<ArrayBuffer>;
  /** Ровная тяжесть и тела, которые притягивают. */
  /** Сетка вместо открытого верха: пар проходит, жидкость нет. */
  mesh: boolean;
  gravity: Vec3; pulls: Pull[]; sites: Site[];
  /** Что налито и какой оно температуры, К. Мощность горячих стенок, Вт/м². */
  substance: Substance; warmth: number; stove: number;
  /** Температура холодных стенок и крышки, К. Ноль – стенки тепла не проводят. */
  chill: number;
  /** Крышка неплотная: давление под ней равно наружному. */
  gap: boolean;
  /** Окружение: давление в атмосферах (0 – пустота), температура, доля пара того же вещества. */
  outside: number; outsideWarmth: number; outsideVapour: number;
  rest: number; topSpeed: number; sweeps: number; capacity: number;
  boxes: Box[]; look: Vec3; distance: number; turn: number; tilt: number;
  start(): Float32Array;
  /** Что доливается в этом кадре. */
  pour(frame: number): Float32Array | null;
}

/** strength – масса, умноженная на постоянную тяготения, м³/с². */
export interface Pull { at: Vec3; strength: number }

/** Ямка на стенке: need – перегрев, при котором в ней рождается пузырь, К; watts – тепло стенки вокруг неё. */
export interface Site { at: Vec3; normal: Vec3; need: number; watts: number }

const PER_CELL = 8;
/** Что стоит в клетке: свободно, стенка, край мира. */
const WALL = 1, OUTSIDE = 2;
const PLAIN = { mesh: false, chill: 0, gap: false, substance: WATER, warmth: 293, stove: 0, outside: 1, outsideWarmth: 293, outsideVapour: 0.012, pulls: [] as Pull[], sites: [] as Site[] };

/** Частицы в прямоугольнике: по две на клетку вдоль каждой стороны, чуть сбитые с мест. */
function block(min: Vec3, max: Vec3, size: number, speed: Vec3, random: () => number): Float32Array {
  const s = size / 2, n = max.map((m, a) => Math.floor((m - min[a]!) / s + 0.01));
  const out = new Float32Array(n[0]! * n[1]! * n[2]! * 6);
  let o = 0;
  for (let k = 0; k < n[2]!; k++) for (let j = 0; j < n[1]!; j++) for (let i = 0; i < n[0]!; i++) {
    [i, j, k].forEach((q, a) => { out[o + a] = min[a]! + (q + 0.25 + 0.5 * random()) * s; out[o + 3 + a] = speed[a]!; });
    o += 6;
  }
  return out;
}

function dice(seed: number): () => number {
  return () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff;
}

function frame(size: Vec3): Box[] {
  const t = 0.006, [x, y, z] = size, out: Box[] = [];
  for (const a of [0, x]) for (const b of [0, z]) out.push({ kind: "edge", min: [a - t, 0, b - t], max: [a + t, y, b + t] });
  for (const h of [0, y]) {
    for (const b of [0, z]) out.push({ kind: "edge", min: [0, h - t, b - t], max: [x, h + t, b + t] });
    for (const a of [0, x]) out.push({ kind: "edge", min: [a - t, h - t, 0], max: [a + t, h + t, z] });
  }
  return out;
}

const floor = (x: number, z: number): Box => ({ kind: "floor", min: [x / 2 - 4, -0.06, z / 2 - 4], max: [x / 2 + 4, -0.012, z / 2 + 4] });

/** Бак 1,8 × 1,1 × 0,8 м: столб жидкости рушится. */
export const wave = (particles: number): Scene => tank("Волна", particles, [0.62, 0.8, 0.8]);
/** Тот же бак, жидкость налита ровно и должна остаться неподвижной. */
export const calm = (particles: number): Scene => tank("Покой", particles, [1.8, 0.4, 0.8]);

function tank(name: string, particles: number, column: Vec3): Scene {
  const room: Vec3 = [1.8, 1.1, 0.8];
  const size = Math.cbrt(PER_CELL * column[0] * column[1] * column[2] / particles);
  const cells = room.map(t => Math.round(t / size)) as Vec3;
  const box = cells.map(c => c * size) as Vec3;
  const random = dice(5);
  const fill = block([0, 0, 0], [Math.min(box[0], column[0] + size / 2), column[1], box[2]], size, [0, 0, 0], random);
  // Сверху бак открыт.
  const solid = new Uint32Array((cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1));
  for (let z = 0; z < cells[2]; z++) for (let x = 0; x < cells[0]; x++) solid[x + (cells[0] + 1) * (cells[1] - 1 + (cells[1] + 1) * z)] = OUTSIDE;
  return {
    ...PLAIN, name, cells, size, solid,
    gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: 4, sweeps: Math.round(46 * Math.max(1, cells[0] / 53)),
    capacity: fill.length / 6, boxes: [floor(box[0], box[2]), ...frame(box)],
    look: [box[0] / 2, 0.36, box[2] / 2], distance: 2.9, turn: 0.55, tilt: 0.36,
    start: () => fill, pour: () => null,
  };
}

/** Стоячий лабиринт 8 × 8 ходов. Кран в левом верхнем ходе, выход один: справа сверху в открытый лоток. */
export function maze(seed: number): Scene {
  const N = 8, P = 4, size = 0.05, tray = 7, exit = N - 2;
  const cells: Vec3 = [N * P + 1 + tray, N * P + 1, 5];
  const open = Array.from({ length: cells[1] }, () => new Uint8Array(cells[0]));
  const random = dice(seed);
  const dig = (x0: number, x1: number, y0: number, y1: number) => { for (let y = y0; y < y1; y++) open[y]!.fill(1, x0, x1); };
  for (let b = 0; b < N; b++) for (let a = 0; a < N; a++) dig(a * P + 1, a * P + P, b * P + 1, b * P + P);
  const seen = new Set([(N - 1) * N]), way: [number, number][] = [[0, N - 1]];
  while (way.length) {
    const [a, b] = way.at(-1)!;
    const next = ([[1, 0], [-1, 0], [0, 1], [0, -1]] as const).map(([x, y]) => [a + x, b + y] as [number, number])
      .filter(([x, y]) => x >= 0 && y >= 0 && x < N && y < N && !seen.has(x + y * N));
    if (!next.length) { way.pop(); continue; }
    const [c, d] = next[Math.floor(random() * next.length)]!;
    seen.add(c + d * N); way.push([c, d]);
    if (a !== c) dig(Math.max(a, c) * P, Math.max(a, c) * P + 1, b * P + 1, b * P + P);
    else dig(a * P + 1, a * P + P, Math.max(b, d) * P, Math.max(b, d) * P + 1);
  }
  dig(N * P, N * P + 1, exit * P + 1, exit * P + P);
  dig(N * P + 1, cells[0], 1, cells[1]);
  const deep = cells[2] * size, m: Vec3 = [cells[0] + 1, cells[1] + 1, cells[2] + 1];
  const solid = new Uint32Array(m[0] * m[1] * m[2]);
  const boxes: Box[] = [floor(cells[0] * size, deep)];
  for (let y = 0; y < cells[1]; y++) for (let x = 0; x < cells[0]; x++) {
    const kind = !open[y]![x] ? WALL : y === cells[1] - 1 ? OUTSIDE : 0;
    for (let z = 0; z < cells[2]; z++) solid[x + m[0] * (y + m[1] * z)] = kind;
    if (kind !== WALL) continue;
    boxes.push({ kind: "wall", min: [x * size, y * size, 0], max: [(x + 1) * size, (y + 1) * size, deep] });
  }
  const top = (N * P - 0.05) * size, capacity = 15000;
  return {
    ...PLAIN, name: "Лабиринт", cells, size, solid, gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: 5, sweeps: 46, capacity, boxes,
    look: [cells[0] * size / 2, (N * P + 1) * size / 2, deep / 2], distance: 2.9, turn: 0.22, tilt: 0.1,
    start: () => new Float32Array(0),
    pour: f => f % 6 ? null : block([1.05 * size, top - 2 * size, 0.05 * size], [3.95 * size, top, deep - 0.05 * size], size, [0, -1, 0], random),
  };
}

/** Чем закрыт верх: ничем; сеткой (пар проходит, жидкость нет); холодной крышкой, тогда и стенки холодные. */
export type Top = "open" | "mesh" | "lid";
/** Кастрюля 30 × 30 см на горячей плите. Код не знает, что в ней. */
export function pot(substance: Substance, outside: number, warmth: number, stove: number, top: Top = "open"): Scene {
  const size = 0.0125, inner = 24, high = 26, depth = 10;
  const cells: Vec3 = [inner, high, inner], side = inner * size;
  const m: Vec3 = [cells[0] + 1, cells[1] + 1, cells[2] + 1], solid = new Uint32Array(m[0] * m[1] * m[2]);
  for (let z = 0; z < inner; z++) for (let x = 0; x < inner; x++) {
    solid[x + m[0] * m[1] * z] = WALL;
    solid[x + m[0] * (high - 1 + m[1] * z)] = top === "lid" ? WALL : OUTSIDE;
  }
  const fill = block([0, size, 0], [side, (1 + depth) * size, side], size, [0, 0, 0], dice(5));
  // Ямки разные: одни просыпаются сразу, другие только на сильном огне. На дне по одной на 2,5 см, на стенках реже.
  const random = dice(11), sites: Site[] = [], need = () => 3 + 9 * random();
  const patch = 2 * size, spot = (k: number) => (k + 0.15 + 0.7 * random()) * patch;
  for (let j = 0; j < inner / 2; j++) for (let i = 0; i < inner / 2; i++) {
    sites.push({ at: [spot(i), size, spot(j)], normal: [0, 1, 0], need: need(), watts: stove * patch * patch });
  }
  for (let k = 0; k < 64; k++) {
    const u = random() * side, y = size * (1.5 + depth * 0.8 * random()), face = k % 4;
    const at: Vec3 = face === 0 ? [0, y, u] : face === 1 ? [side, y, u] : face === 2 ? [u, y, 0] : [u, y, side];
    const normal: Vec3 = face === 0 ? [1, 0, 0] : face === 1 ? [-1, 0, 0] : face === 2 ? [0, 0, 1] : [0, 0, -1];
    sites.push({ at, normal, need: need(), watts: 0 });
  }
  return {
    ...PLAIN, sites, name: "Кастрюля", mesh: top === "mesh", chill: top === "lid" ? PLAIN.outsideWarmth : 0, gap: top === "lid", substance, warmth, stove, outside,
    cells, size, solid, gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: 3, sweeps: 40, capacity: fill.length / 6,
    boxes: [floor(side, side), { kind: "wall", min: [0, 0, 0], max: [side, size, side] }, ...frame([side, high * size, side])],
    look: [side / 2, 0.11, side / 2], distance: 0.72, turn: 0.5, tilt: 0.35, start: () => fill, pour: () => null,
  };
}
