import type { Vec3 } from "../math/vector";
import { EDGE } from "../matter/looks";
import { AIR, ALUMINIUM, GLASS, WATER, type Substance } from "../matter/substances";
import type { Box, Scene, Tool, View } from "./scene";
import { ball, block, brick, dice, nearest, tap } from "./shapes";
import { airOf, EARTH, PER_CELL, ROOM, usual } from "./usual";
import { BASE, GROUND, PANE, vessel } from "./vessel";
import type { Drops, Grip } from "./world";
import { ballOf, brickOf } from "../body/solid";
import { fence, type Fineness, type Yard } from "./yard";

/** Чем закрыт верх: ничем; сеткой (пар проходит, жидкость нет); крышкой с щелью. */
export type Top = "open" | "mesh" | "lid";
/** Кусок: из чего, какой формы, где середина (от угла сосуда) и какой он температуры, К. */
export interface Body { stuff: Substance; half?: Vec3; radius?: number; at: Vec3; warmth?: number; /** С какой скоростью уже летит, м/с. */ speed?: Vec3 }
/** Сцена словами: сосуд, что в нём и чем можно вмешаться. Размеры в метрах, от угла сосуда. Физики здесь нет. */
export interface Recipe {
  name: string; hint?: string; vessel: Vec3; cell: number;
  /** Сколько клеток комнаты вокруг сосуда и над краем. */
  around?: number; above?: number; top?: Top;
  /** Стекло: толщина и температура. Дно: из чего, толщина, температура; не сказано – тоже стекло. */
  pane?: { thick: number; warmth?: number }; base?: { stuff: Substance; thick: number; warmth: number };
  /** Плита под дном, Вт/м²; давление снаружи, атм. */
  stove?: number; outside?: number;
  /** Чем поливают и что налито: вещество, его температура, глубина и ширина столба (не сказано – до стенки). */
  liquid?: { stuff?: Substance; warmth: number; depth?: number; wide?: number };
  /** Что налито ещё: вещество и какое место оно занимает, от угла сосуда. */
  pours?: { stuff: Substance; low: Vec3; high: Vec3; warmth?: number }[];
  /** Перегородки поперёк сосуда: сколько метров от ближней стенки до каждой. Толщиной в клетку, из того же стекла. */
  fences?: number[];
  bodies?: Body[];
  /** Тела хранятся формой, а не частицами: на сколько осколков завести место и мельче куба с какой стороной, м, их не отделять. Тепла такие сцены пока не знают. */
  shapes?: { shards: number; crumb: number; law?: Fineness };
  /** Какой из кусков держат и на сколько метров его сразу опустить. */
  held?: { body: number; down: number };
  /** Что случится само: кусок упадёт на таком-то кадре; кран течёт всё время. */
  later?: { frame: number; body: Body }; jet?: { at: Vec3; radius: number; speed: number };
  tools?: Tool[]; hurry?: number;
  /** Сколько литров ещё поместится сверх того, что есть. */
  spare?: number;
  /** Самая большая скорость, м/с, и проходы давления: не сказано – считаем сами. */
  topSpeed?: number; sweeps?: number;
  view?: Partial<Omit<View, "boxes" | "floor">>;
}

/** Сколько тел можно добросить в сцену из форм. */
const THROWN = 64;
/** Что рецепт не сказал. */
const plain = { around: 3, above: 6, top: "open", pane: { thick: 0.006 }, stove: 0, outside: 1, liquid: { warmth: ROOM }, pours: [], fences: [], bodies: [], tools: [], hurry: 1, spare: 0, view: {} } satisfies Partial<Recipe>;
type Whole = Recipe & Required<Pick<Recipe, keyof typeof plain>>;
/** Где в мире то, о чём рецепт говорит от угла сосуда: внутренность, м, отступ до неё и номер каждого вещества. */
interface Frame { wide: Vec3; edge: number; high: number; spot: (v: Vec3) => Vec3; kinds: Substance[] }

/** Собирает сцену по рецепту. */
export function cook(recipe: Recipe): Scene {
  const all: Whole = { ...plain, ...recipe }, { cell: size, around, above, top, pane, base, stove, outside, liquid, tools, hurry, view } = all;
  const inner = recipe.vessel.map(v => Math.round(v / size)) as Vec3, brim = inner[1], edge = (around + 1) * size, wide = inner.map(c => c * size) as Vec3, high = (brim + above) * size;
  const { cells, solid, made, heats, boxes } = vessel([inner[0], brim + above, inner[2]], size, pane.thick, top === "lid" ? "lid" : "open", base?.stuff ?? null, brim, around, all.fences.map(z => Math.round(z / size)));
  heats.forEach((_, i) => { if (made[i] === BASE) heats[i] = base!.warmth; else if (made[i] === PANE) heats[i] = pane.warmth ?? ROOM; });
  const kinds = kindsOf(all), frame: Frame = { wide, edge, high, kinds, spot: v => [v[0] + edge, v[1] + size, v[2] + edge] };
  // Быстрее всего здесь то, что бросили или пустили струёй с самого верха.
  const fast = Math.max(0, ...tools.map(t => t.kind === "air" ? 0 : t.speed)), far = Math.max(...wide);
  return {
    ...usual(), name: recipe.name, hint: recipe.hint ?? "", hurry, tools, reach: { low: [edge, size, edge], high: [edge + wide[0], (cells[1] - 1) * size, edge + wide[2]] },
    kinds, air: airOf(kinds), pours: kinds.map((_, k) => k ? 0 : 1), thick: kinds.map((_, k) => k === PANE ? pane.thick : k === BASE && base ? base.thick : 0), warmth: liquid.warmth, stove, outside, mesh: top === "mesh", gap: top === "lid" && outside > 0,
    cells, size, solid, made, heats, gravity: [0, -EARTH, 0], topSpeed: recipe.topSpeed ?? Math.sqrt(fast ** 2 + 2 * EARTH * high), sweeps: recipe.sweeps ?? 40,
    ...grainsOf(all, frame), ...(recipe.shapes && { yard: yardOf(all, recipe.shapes, frame, boxes) }),
    boxes, floor: GROUND, look: view.look ?? [edge + wide[0] / 2, wide[1] * 0.4, edge + wide[2] / 2], distance: view.distance ?? far * 2.1, turn: view.turn ?? 0.4, tilt: view.tilt ?? 0.35,
  };
}

/** Все вещества сцены. Порядок первых четырёх – налитое, воздух, стекло, дно – знает vessel. */
function kindsOf({ liquid, pours, base, bodies, later, tools }: Whole): Substance[] {
  return [...new Set([liquid.stuff ?? WATER, AIR, GLASS, base?.stuff ?? ALUMINIUM, ...pours.map(p => p.stuff), ...[...bodies, ...(later ? [later.body] : [])].map(b => b.stuff), ...tools.flatMap(t => t.kind === "air" ? [] : [t.stuff])])];
}

/** Всё, что в сцене из частиц: налитое, куски, что упадёт и потечёт само и на сколько частиц завести место. Тела-формы сюда не входят. */
function grainsOf({ cell: size, liquid, pours, bodies: all, shapes, held, later, jet, tools, spare }: Whole, { wide, edge, high, spot, kinds }: Frame): Pick<Scene, "lumps" | "capacity" | "start" | "puts" | "grip" | "pour"> {
  const bodies = shapes ? [] : all, grid = (v: number) => Math.round(v * 2 / size) * size / 2; // края куска – на полуклетках: столько занимает частица
  const lay = ({ stuff, half, radius, at, warmth = ROOM }: Body): Drops => ({
    warmth, made: kinds.indexOf(stuff),
    ...(half ? brick(spot(at).map((v, a) => grid(v - half[a]!)) as Vec3, spot(at).map((v, a) => grid(v + half[a]!)) as Vec3, size) : ball(spot(at), radius!, size)),
  });
  const more = pours.map(({ stuff, low, high, warmth = ROOM }): Drops => ({ warmth, made: kinds.indexOf(stuff), drops: block(spot(low), spot(high), size, [0, 0, 0], dice(5)) }));
  const puts = bodies.map(lay), falls = later && lay(later.body), start = poured(liquid, wide, edge, size, puts, at => shapes !== undefined && all.some(b => within(b, at.map((v, a) => v - spot(b.at)[a]!) as Vec3))), run = jet && tap(spot(jet.at), jet.radius, jet.speed, size);
  const count = (d: Drops) => d.drops.length / 6, sum = (list: Drops[]) => list.reduce((n, d) => n + count(d), 0), before = start.length / 6;
  return {
    lumps: shapes ? [] : [...new Set([...puts, ...(falls ? [falls] : [])].map(d => d.made!).concat(tools.flatMap(t => t.kind === "throw" ? [kinds.indexOf(t.stuff)] : [])))],
    capacity: before + sum(puts) + sum(more) + (falls ? count(falls) : 0) + Math.ceil(spare / 1000 * PER_CELL / size ** 3 - 1e-6),
    start: () => start, puts: [...puts, ...more], grip: held ? grip(held, bodies[held.body]!, puts[held.body]!, before + sum(puts.slice(0, held.body)), spot, wide, high, size) : null,
    pour: (f, g) => falls && f === later!.frame ? falls : run ? { drops: run(f, g), warmth: liquid.warmth } : null,
  };
}

/** Двор: стенки сосуда и тела, которые хранятся формой. */
function yardOf({ bodies, tools }: Whole, { shards, crumb, law }: NonNullable<Recipe["shapes"]>, { spot, kinds }: Frame, boxes: Box[]): Yard {
  const made = [...new Set([...bodies.map(b => b.stuff), ...tools.flatMap(t => t.kind === "throw" ? [t.stuff] : [])])].map(s => kinds.indexOf(s));
  return { made, things: [...fence(boxes.filter(b => b.look !== EDGE), PANE), ...bodies.map(b => ({ solid: b.half ? brickOf(b.half) : ballOf(b.radius!), kind: kinds.indexOf(b.stuff), at: spot(b.at), speed: b.speed }))], seats: THROWN + bodies.length + boxes.length, shards, crumb, ...(law ? { law } : {}) };
}

/** Внутри ли тела точка; at – от его середины. */
const within = ({ half, radius }: Body, at: Vec3) => half ? at.every((v, a) => Math.abs(v) < half[a]!) : Math.hypot(...at) < radius!;

/** Налитое. Там, где уже стоит кусок или тело (dry), его нет. */
function poured({ depth, wide: column }: NonNullable<Recipe["liquid"]>, wide: Vec3, edge: number, size: number, puts: Drops[], dry: (at: Vec3) => boolean): Float32Array {
  if (!depth) return new Float32Array(0);
  const all = block([edge, size, edge], [edge + Math.min(wide[0], (column ?? wide[0]) + size / 2), size + depth, edge + wide[2]], size, [0, 0, 0], dice(5));
  const taken = new Set<number>(), key = (d: Float32Array, p: number) => [0, 1, 2].reduce((n, a) => n * 4096 + Math.floor(d[p + a]! * 2 / size), 0), fill: number[] = [];
  for (const { drops } of puts) for (let p = 0; p < drops.length; p += 6) taken.add(key(drops, p));
  for (let p = 0; p < all.length; p += 6) if (!taken.has(key(all, p)) && !dry([all[p]!, all[p + 1]!, all[p + 2]!])) for (let k = 0; k < 6; k++) fill.push(all[p + k]!);
  return new Float32Array(fill);
}

/** За что держат кусок: за частицу в его середине. Водить можно так, чтобы он не задел сосуд. */
function grip({ down }: NonNullable<Recipe["held"]>, { half, at: middle }: Body, { drops }: Drops, before: number, spot: (v: Vec3) => Vec3, wide: Vec3, high: number, size: number): Grip {
  const h = half!, who = nearest(drops, spot(middle)), at = [...drops.subarray(who * 6, who * 6 + 3)] as Vec3, gap = 0.1 * size, low = spot([h[0] + gap, h[1] + gap, h[2] + gap]), top = spot([wide[0] - h[0] - gap, high - size - h[1] - gap, wide[2] - h[2] - gap]);
  return { who: before + who, at, to: [at[0], at[1] - down, at[2]], half: h, low, high: top };
}
