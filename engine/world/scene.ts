import { AIR, ALUMINIUM, DYED, GLASS, WATER, type Substance } from "../matter/substances";
import { block, brick as solidBrick, dice, nearest, tap } from "./shapes";
import { BASE, floor, OUTSIDE, PANE, ROOM, vessel, WALL } from "./vessel";

export type Vec3 = [number, number, number];
export interface Box { min: Vec3; max: Vec3; kind: "wall" | "edge" | "floor" | "glass" | "metal" }

/** Что дано с самого начала: место, стенки, жидкость. Как считать, сцена не знает. */
export interface Scene {
  name: string;
  cells: Vec3; size: number; solid: Uint32Array<ArrayBuffer>;
  /** Ровная тяжесть и тела, которые притягивают. */
  /** Сетка вместо открытого верха: пар проходит, жидкость нет. */
  mesh: boolean;
  gravity: Vec3; pulls: Pull[];
  /** Что налито (доли по массе, по местам в kinds) и какой оно температуры, К. Мощность горячих стенок, Вт/м². */
  pours: number[]; warmth: number; stove: number;
  /** Все вещества сцены. Порядок любой: ядро не знает, какое из них главное. */
  kinds: Substance[];
  /** Из чего клетки стенок (номер вещества) и какой они толщины, м. */
  made: Uint8Array; thick: number[];
  /** Температура каждой стенки в начале, К. */
  heats: Float32Array;
  /** Во сколько раз тепло идёт быстрее, чем в жизни: нагрев и таяние спешат, движение и испарение – нет. Об этом написано на экране. */
  hurry: number;
  /** Чем можно вмешаться, докуда достаёт рука (внутренность сосуда, м) и что сказать зрителю. */
  tools: Tool[]; reach: { low: Vec3; high: Vec3 }; hint: string;
  /** Крышка неплотная: давление под ней равно наружному. */
  gap: boolean;
  /** Окружение: давление в атмосферах (0 – пустота), температура, доли молекул каждого вещества в воздухе. */
  outside: number; outsideWarmth: number; air: number[];
  /** Пылинок в кубометре, на них садится туман. Измерено в паровых струях: 6·10⁹ в отфильтрованном воздухе, 10¹² с дымом (Fourcade и др., 2026, arXiv 2609.14787). Берём кухню. */
  dust: number;
  rest: number; topSpeed: number; sweeps: number; capacity: number;
  boxes: Box[]; look: Vec3; distance: number; turn: number; tilt: number;
  start(): Float32Array; /** Грани, если с самого начала лежит твёрдое. */ firstFaces?: Float32Array<ArrayBuffer> | undefined;
  /** Будет ли в сцене твёрдое, положенное или брошенное. Застывающее само ядро видит по числам. */
  stiff: boolean;
  /** Что ещё лежит с самого начала и за что держат. */
  puts: Drops[]; grip: Grip | null;
  /** Что доливается в этом кадре. Струя выходит под той тяжестью, какая сейчас, м/с². */
  pour(frame: number, gravity: Vec3): Drops | null;
}

/** Воздействие снаружи: бросить кусок, лить струю, поменять воздух в комнате (температура, К). Больше в мир вмешаться нечем. */
export type Tool = { title: string } & ({ kind: "throw"; stuff: Substance; radius: number; warmth: number; speed: number } | { kind: "pour"; stuff: Substance; radius: number; warmth: number; speed: number } | { kind: "air"; warmth: number });

/** Порция вещества: места и скорости по шесть чисел и своя температура, К. */
export interface Drops { drops: Float32Array; warmth: number; /** Номер вещества, если это не то, что налито. */ made?: number; /** Грани положенного твёрдого, см. ways/gpu/face. */ faces?: Float32Array<ArrayBuffer> }

/** За какую частицу держат кусок, где она, куда её ведут и каков кусок в полразмера. */
export interface Grip { who: number; at: Vec3; to: Vec3; half: Vec3; /** Докуда его можно увести. */ low: Vec3; high: Vec3 }

/** strength – масса, умноженная на постоянную тяготения, м³/с². */
export interface Pull { at: Vec3; strength: number }

/** Плотность налитого, кг/м³: объёмы складываются. */
export const densityOf = (s: Pick<Scene, "kinds" | "pours">) => 1 / s.kinds.reduce((v, m, k) => v + s.pours[k]! / m.density, 0);

export const PER_CELL = 8;
/** Воздух комнаты: из каждого вещества его доля, какая в нём обычно бывает. */
export const airOf = (kinds: Substance[]) => { const all = kinds.reduce((s, m) => s + (m.aired ?? 0), 0); return kinds.map(m => (m.aired ?? 0) / all); };
export const PLAIN = { hurry: 1, tools: [] as Tool[], reach: { low: [0, 0, 0] as Vec3, high: [0, 0, 0] as Vec3 }, hint: "", mesh: false, gap: false, pours: [1, 0, 0, 0], kinds: [WATER, AIR, GLASS, ALUMINIUM], thick: [0, 0, 0.01, 0.005], warmth: 293, stove: 0, outside: 1, outsideWarmth: 293, air: airOf([WATER, AIR, GLASS, ALUMINIUM]), pulls: [] as Pull[], dust: 5e10, stiff: false, puts: [] as Drops[], grip: null as Grip | null };

/** Бак 1,8 × 1,1 × 0,8 м: столб жидкости рушится. */
export const wave = (particles: number): Scene => tank("Волна", particles, [0.62, 0.8, 0.8]);
/** Тот же бак, жидкость налита ровно и должна остаться неподвижной. */
export const calm = (particles: number): Scene => tank("Покой", particles, [1.8, 0.4, 0.8]);

function tank(name: string, particles: number, column: Vec3): Scene {
  const room: Vec3 = [1.8, 1.1, 0.8];
  const size = Math.cbrt(PER_CELL * column[0] * column[1] * column[2] / particles);
  const inner = room.map(t => Math.round(t / size)) as Vec3, box = inner.map(c => c * size) as Vec3;
  const thick = 0.01, { cells, solid, made, heats, boxes } = vessel(inner, size, thick, "open");
  const random = dice(5);
  const fill = block([size, size, size], [size + Math.min(box[0], column[0] + size / 2), size + column[1], size + box[2]], size, [0, 0, 0], random);
  return {
    ...PLAIN, name, cells, size, solid, made, heats, thick: [0, 0, thick, 0],
    gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: 4, sweeps: Math.round(46 * Math.max(1, inner[0] / 53)),
    capacity: fill.length / 6, boxes: [floor(cells[0] * size, cells[2] * size), ...boxes],
    look: [box[0] / 2 + size, 0.36 + size, box[2] / 2 + size], distance: 2.9, turn: 0.55, tilt: 0.36,
    start: () => fill, pour: () => null,
  };
}

/** Стоячий лабиринт 8 × 8 ходов. Кран в левом верхнем ходе, выход один: справа сверху в открытый лоток. */
export function maze(seed: number): Scene {
  const N = 8, P = 4, size = 0.05, tray = 7, exit = N - 2;
  const cells: Vec3 = [N * P + 1 + tray, N * P + 1, 7];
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
  const deep = (cells[2] - 1) * size, near = size, m: Vec3 = [cells[0] + 1, cells[1] + 1, cells[2] + 1];
  const solid = new Uint32Array(m[0] * m[1] * m[2]), made = new Uint8Array(solid.length), heats = new Float32Array(solid.length).fill(ROOM);
  const boxes: Box[] = [floor(cells[0] * size, deep), ...[near - 0.006, deep].map((z): Box => ({ kind: "glass", min: [0, 0, z], max: [cells[0] * size, cells[1] * size, z + 0.006] }))];
  for (let y = 0; y < cells[1]; y++) for (let x = 0; x < cells[0]; x++) {
    const kind = !open[y]![x] ? WALL : y === cells[1] - 1 ? OUTSIDE : 0;
    for (let z = 0; z < cells[2]; z++) {
      const i = x + m[0] * (y + m[1] * z), pane = !z || z === cells[2] - 1;
      solid[i] = pane ? WALL : kind; if (solid[i] === WALL) made[i] = PANE;
    }
  }
  // Стены – брусками как можно крупнее: их меньше, а место то же.
  const done = open.map(row => row.slice()), shut = (x: number, y: number) => x < cells[0] && y < cells[1] && !done[y]![x];
  for (let y = 0; y < cells[1]; y++) for (let x = 0; x < cells[0]; x++) {
    if (!shut(x, y)) continue;
    let wide = 1, tall = 1;
    while (shut(x + wide, y)) wide++;
    while (Array.from({ length: wide }, (_, k) => shut(x + k, y + tall)).every(Boolean)) tall++;
    for (let k = 0; k < tall; k++) done[y + k]!.fill(1, x, x + wide);
    boxes.push({ kind: "wall", min: [x * size, y * size, near], max: [(x + wide) * size, (y + tall) * size, deep] });
  }
  const capacity = 15000, jet = tap([2.5 * size, (N * P - 0.05) * size, (near + deep) / 2], 0.065, 2.1, size);
  return {
    ...PLAIN, name: "Лабиринт", kinds: [DYED, AIR, GLASS, ALUMINIUM], cells, size, solid, made, heats, thick: [0, 0, size, 0], gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: 5, sweeps: 46, capacity, boxes,
    look: [cells[0] * size / 2, (N * P + 1) * size / 2, deep / 2], distance: 2.9, turn: 0.22, tilt: 0.1,
    start: () => new Float32Array(0),
    pour: (f, g) => ({ drops: jet(f, g), warmth: ROOM }),
  };
}

/** Чем закрыт верх: ничем; сеткой (пар проходит, жидкость нет); холодной крышкой, тогда и стенки холодные. */
export type Top = "open" | "mesh" | "lid";
/** Кастрюля 30 × 30 см на горячей плите. Код не знает, что в ней. */
export function pot(substance: Substance, outside: number, warmth: number, stove: number, top: Top = "open"): Scene {
  // Без крышки ведём воздух ещё на четверть метра выше края: там и виден пар.
  const size = 0.0125, wide = 24, depth = 10, shut = top === "lid", brim = shut ? 24 : 18, high = shut ? 24 : 40, side = wide * size, thick = 0.004;
  const around = shut ? 0 : 7, edge = (around + 1) * size;
  const { cells, solid, made, heats, boxes } = vessel([wide, high, wide], size, thick, shut ? "lid" : "open", BASE, brim, around);
  // Дно греется плитой вместе с жидкостью; остальные стенки – комнатные.
  heats.forEach((_, i) => { if (!stove || made[i] === BASE) heats[i] = warmth; });
  const fill = block([edge, size, edge], [edge + side, (1 + depth) * size, edge + side], size, [0, 0, 0], dice(5));
  return {
    ...PLAIN, name: "Кастрюля", mesh: top === "mesh", gap: top === "lid" && outside > 0, kinds: [substance, AIR, GLASS, ALUMINIUM], air: airOf([substance, AIR, GLASS, ALUMINIUM]), warmth, stove, outside,
    cells, size, solid, made, heats, thick: [0, 0, thick, 0.005], gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: 3, sweeps: 40, capacity: fill.length / 6,
    boxes: [floor(cells[0] * size, cells[2] * size), ...boxes],
    look: [side / 2 + edge, shut ? 0.12 : 0.19, side / 2 + edge], distance: shut ? 0.72 : 0.95, turn: 0.5, tilt: 0.35, start: () => fill, pour: () => null,
  };
}

export type Case = "melt" | "freeze" | "dip" | "pour" | "drop";
/** Одни и те же опыты с любым веществом. Все температуры – от его точки плавления, вещество код не знает. */
export function forge(substance: Substance, what: Case): Scene {
  const dip = what === "dip", drop = what === "drop", melt = what === "melt", chilled = what === "freeze" || what === "pour";
  const size = 0.005, wide = 20, brim = 16, high = dip ? 30 : 24, around = 4, edge = (around + 1) * size, side = wide * size, melts = substance.melts;
  const { cells, solid, made, heats, boxes } = vessel([wide, high, wide], size, 0.004, "open", BASE, brim, around);
  // Чуть горячее плавления; холодный металл – комнатный, а если вещество плавится холоднее комнаты – остуженный жидким азотом до 100 К. Холоднее нельзя: на нём сжижался бы сам воздух.
  const warm = melts * 1.005, cold = melts > 1.3 * ROOM ? ROOM : 100, hot = melts * 1.15, frozen = melts * 0.95;
  // Плита, на которой тает, горячее плавления, но далека от кипения: иначе пар подбрасывал бы кусок.
  const plate = Math.min(melts + 80, 0.5 * (melts + substance.boils)), mid = around + 1 + wide / 2;
  heats.forEach((_, i) => { heats[i] = made[i] === BASE ? chilled ? cold : melt ? plate : drop ? hot : warm : made[i] === PANE ? drop ? hot : melt || what === "pour" ? ROOM : warm : ROOM; });
  // У жидкости частицы лежат как попало, у твёрдого – рядами.
  const random = dice(5), brick = (min: Vec3, max: Vec3, speed: Vec3 = [0, 0, 0], place = random) => block(min.map(v => v * size) as Vec3, max.map(v => v * size) as Vec3, size, speed, place), rows = (min: Vec3, max: Vec3) => solidBrick(min.map(v => v * size) as Vec3, max.map(v => v * size) as Vec3, size);
  const lump = melt ? rows([mid - 6, 1, mid - 6], [mid + 6, 7, mid + 6]) : drop ? rows([mid - 4, 15, mid - 4], [mid + 4, 21, mid + 4]) : null;
  const fill = melt ? lump!.drops : what === "pour" ? new Float32Array(0) : brick([around + 1, 1, around + 1], [around + 1 + wide, 13, around + 1 + wide]), poured = 12000;
  // Холодный брусок – такое же вещество из частиц, как и всё остальное; его держат и ведут. Сначала он висит над жидкостью.
  const rod = dip ? rows([mid - 3, 15, mid - 3], [mid + 3, 28, mid + 3]) : null, middle: Vec3 = [mid * size, 21.5 * size, mid * size], who = rod ? nearest(rod.drops, middle) : 0, at = rod ? [...rod.drops.subarray(who * 6, who * 6 + 3)] as Vec3 : null, half: Vec3 = [3 * size, 6.5 * size, 3 * size];
  const jet = tap([mid * size, 22.5 * size, mid * size], 0.0045, 0.8, size);
  const room = (wide / 2 - 0.1) * size - half[0], low: Vec3 = [mid * size - room, 1.1 * size + half[1], mid * size - room], top: Vec3 = [mid * size + room, (high - 0.1) * size - half[1], mid * size + room];
  return {
    ...PLAIN, name: "Застывание", kinds: [substance, AIR, GLASS, ALUMINIUM], air: airOf([substance, AIR, GLASS, ALUMINIUM]),
    // Плита толстая: ей есть куда забрать тепло и откуда его отдать.
    thick: [0, 0, 0.004, chilled || melt ? 0.05 : 0.005], warmth: melt ? frozen : drop ? hot : warm,
    cells, size, solid, made, heats, gravity: [0, -9.81, 0], rest: PER_CELL, topSpeed: what === "pour" ? 2 : 1.5, sweeps: 40, capacity: (fill.length + (drop ? lump!.drops.length : 0) + (rod?.drops.length ?? 0)) / 6 + (what === "pour" ? poured : 0),
    boxes: [floor(cells[0] * size, cells[2] * size), ...boxes], look: [mid * size, dip ? 0.06 : 0.045, mid * size], distance: dip ? 0.33 : 0.27, turn: 0.5, tilt: 0.42, start: () => fill,
    stiff: true, firstFaces: lump?.faces, puts: rod ? [{ ...rod, warmth: cold, made: BASE }] : [], grip: at && { at, to: [at[0], at[1] - 9 * size, at[2]], who: fill.length / 6 + who, half, low, high: top },
    pour: (f, g) => drop && f === 30 ? { ...lump!, warmth: melts * 0.7 } : what === "pour" ? { drops: jet(f, g), warmth: warm } : null,
  };
}
