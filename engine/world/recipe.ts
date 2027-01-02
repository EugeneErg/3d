import { spreadsOf } from "../laws/flow";
import type { Vec3 } from "../math/vector";
import { AIR, ALUMINIUM, GLASS, WATER, type Substance } from "../matter/substances";
import type { Look } from "../matter/looks";
import type { Box, Scene, Tool, View } from "./scene";
import { block, dice, tap } from "./shapes";
import { airOf, EARTH, PER_CELL, ROOM, usual } from "./usual";
import { BASE, GROUND, PANE, vessel } from "./vessel";
import type { Drops, Grip } from "./world";
import type { Fineness, Thing } from "./yard";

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
  /** Ветер, м/с. */
  wind?: Vec3;
  /** Чем поливают и что налито: вещество, его температура, глубина и ширина столба (не сказано – до стенки). */
  liquid?: { stuff?: Substance; warmth: number; depth?: number; wide?: number };
  /** Что налито ещё: вещество и какое место оно занимает, от угла сосуда. */
  pours?: { stuff: Substance; low: Vec3; high: Vec3; warmth?: number }[];
  /** Сыпучее кучей: столбы, что стоят с начала, углы от угла сосуда. Струя jet тогда сыплет на неё. */
  pile?: { stuff: Substance; blocks: { low: Vec3; high: Vec3 }[] };
  /** Стеклянные бруски внутри: полки, перегородки, ступени. Углы – от угла сосуда; тоньше клетки не бывает. */
  blocks?: { low: Vec3; high: Vec3; look?: Look }[];
  bodies?: Body[];
  /** Как подробно дробить тела; не сказано – по размеру клетки. */
  shapes?: Fineness;
  /** Какой из кусков держат и на сколько метров его сразу опустить. */
  held?: { body: number; down: number; /** Ведёт машина, а не палец. */ course?(time: number): Vec3 };
  /** Что случится само: кусок упадёт на таком-то кадре; кран течёт всё время. */
  later?: { frame: number; body: Body }; jet?: { at: Vec3; radius: number; speed: number };
  /** Что всё время идёт в воздух: откуда (от угла сосуда), какого радиуса, с какой скоростью, что и сколько, кг/с. */
  puffs?: { stuff: Substance; at: Vec3; radius: number; speed: Vec3; warmth: number; rate: number }[];
  tools?: Tool[]; hurry?: number;
  /** Сколько литров ещё поместится сверх того, что есть. */
  spare?: number;
  /** Самая большая скорость, м/с, и проходы давления: не сказано – считаем сами. */
  topSpeed?: number; sweeps?: number;
  view?: Partial<Omit<View, "boxes" | "floor">>;
}

/** Что рецепт не сказал. */
const plain = { around: 3, above: 6, top: "open", pane: { thick: 0.006 }, stove: 0, outside: 1, wind: [0, 0, 0], liquid: { warmth: ROOM }, pours: [], blocks: [], bodies: [], puffs: [], tools: [], hurry: 1, spare: 0, view: {} } satisfies Partial<Recipe>;
type Whole = Recipe & Required<Pick<Recipe, keyof typeof plain>>;
/** Где в мире то, о чём рецепт говорит от угла сосуда: внутренность, м, отступ до неё и номер каждого вещества. */
interface Frame { wide: Vec3; edge: number; high: number; spot: (v: Vec3) => Vec3; kinds: Substance[] }

/** Собирает сцену по рецепту. */
export function cook(recipe: Recipe): Scene {
  const all: Whole = { ...plain, ...recipe }, { cell: size, around, above, top, pane, base, stove, outside, liquid, tools, hurry, view } = all;
  const inner = recipe.vessel.map(v => Math.round(v / size)) as Vec3, brim = inner[1], edge = (around + 1) * size, wide = inner.map(c => c * size) as Vec3, high = (brim + above) * size;
  const { cells, solid, made, heats, boxes } = vessel([inner[0], brim + above, inner[2]], size, pane.thick, top === "lid" ? "lid" : "open", base?.stuff ?? null, brim, around, all.blocks.map(({ low, high, look }) => { const from = low.map(v => Math.round(v / size)) as Vec3; return { look, low: from, high: high.map((v, a) => Math.max(from[a]! + 1, Math.round(v / size))) as Vec3 }; }));
  heats.forEach((_, i) => { if (made[i] === BASE) heats[i] = base!.warmth; else if (made[i] === PANE) heats[i] = pane.warmth ?? ROOM; });
  const airy = all.puffs.length > 0 || tools.some(t => t.kind === "breathe");
  const kinds = kindsOf(all), frame: Frame = { wide, edge, high, kinds, spot: v => [v[0] + edge, v[1] + size, v[2] + edge] };
  // Быстрее всего здесь то, что бросили или пустили струёй с самого верха.
  const fast = Math.max(0, ...tools.map(t => t.kind === "air" || t.kind === "breathe" ? 0 : t.speed)), far = Math.max(...wide);
  return {
    ...usual(), name: recipe.name, hint: recipe.hint ?? "", hurry, tools, airy, breathes: () => all.puffs.map(({ stuff, at, ...p }) => ({ ...p, at: frame.spot(at), made: kinds.indexOf(stuff) })), reach: { low: [edge, size, edge], high: [edge + wide[0], (cells[1] - 1) * size, edge + wide[2]] },
    kinds, air: airOf(kinds), pours: kinds.map((_, k) => k ? 0 : 1), thick: kinds.map((_, k) => k === PANE ? pane.thick : k === BASE && base ? base.thick : 0), warmth: liquid.warmth, stove, outside, wind: all.wind, mesh: top === "mesh", gap: top === "lid" && outside > 0,
    cells, size, solid, made, heats, gravity: [0, -EARTH, 0], topSpeed: recipe.topSpeed ?? Math.sqrt(fast ** 2 + 2 * EARTH * high), sweeps: recipe.sweeps ?? 40,
    ...grainsOf(all, frame, airy), ...yardOf(all, frame),
    boxes, floor: GROUND, look: view.look ?? [edge + wide[0] / 2, wide[1] * 0.4, edge + wide[2] / 2], distance: view.distance ?? far * 2.1, turn: view.turn ?? 0.4, tilt: view.tilt ?? 0.35,
  };
}

/** Все вещества сцены. Порядок первых четырёх – налитое, воздух, стекло, дно – знает vessel. */
function kindsOf({ liquid, puffs, pours, pile, base, bodies, later, tools }: Whole): Substance[] {
  return [...new Set([liquid.stuff ?? WATER, AIR, GLASS, base?.stuff ?? ALUMINIUM, ...pours.map(p => p.stuff), ...puffs.map(p => p.stuff), ...(pile ? [pile.stuff] : []), ...[...bodies, ...(later ? [later.body] : [])].map(b => b.stuff), ...tools.flatMap(t => t.kind === "air" ? [] : [t.stuff])])];
}

/** Тело на своём месте в мире. */
const stand = ({ stuff, half, radius, at, speed, warmth = ROOM }: Body, { spot, kinds }: Frame): Thing => ({ kind: kinds.indexOf(stuff), half, radius, at: spot(at), speed, warmth });
/** Сколько частиц тепла поместится в теле: не больше, чем долей шириной в частицу в ящике вокруг него. */
const warms = ({ half, radius }: Body, size: number) => (half ?? [radius!, radius!, radius!]).reduce((n, h) => n * Math.ceil(4 * h / size - 1e-6), 1);

/** Частиц на сцену, где течь нечему: хоть одно место завести надо. */
const SPARE = 64;
/** Всё, что в сцене из частиц: налитое, что потечёт само и на сколько частиц завести место. У тел они тоже есть – частицы тепла. */
function grainsOf({ cell: size, liquid, pours, blocks, bodies, later, shapes, pile, jet, spare }: Whole, { wide, edge, spot, kinds }: Frame, airy: boolean): Pick<Scene, "capacity" | "start" | "puts" | "pour"> {
  const puts = pours.map(({ stuff, low, high, warmth = ROOM }): Drops => ({ warmth, made: kinds.indexOf(stuff), drops: block(spot(low), spot(high), size, [0, 0, 0], dice(5)) }));
  const start = poured(liquid, wide, edge, size, at => blocks.some(({ low, high }) => { const from = spot(low), to = spot(high); return at.every((v, a) => v > from[a]! && v < to[a]!); }) || bodies.some(b => within(b, at.map((v, a) => v - spot(b.at)[a]!) as Vec3))), run = jet && !pile && tap(spot(jet.at), jet, size);
  const poured_ = start.length / 6 + puts.reduce((n, d) => n + d.drops.length / 6, 0) + Math.ceil(spare / 1000 * PER_CELL / size ** 3 - 1e-6);
  if (airy) return { capacity: Math.max(poured_, SPARE), start: () => start, puts, pour: () => null };
  // Ничего не налито, а тела велено дробить или насыпана куча – это пустая комната: греться там не от чего.
  return { capacity: (shapes || pile) && !poured_ ? 0 : poured_ + [...bodies, ...(later ? [later.body] : [])].reduce((n, b) => n + warms(b, size), 0), start: () => start, puts, pour: (f, g) => run ? { ...run(f, g), warmth: liquid.warmth } : null };
}

/** Тела: какие стоят с начала, какое упадёт само, какое держат. Нет ни их, ни того, чем их бросить, – нет и двора. */
function yardOf({ cell, bodies, later, held, tools, shapes, pile, blocks, jet }: Whole, frame: Frame): Pick<Scene, "yard" | "grip" | "falls" | "sows"> {
  const thrown = tools.flatMap(t => t.kind === "throw" ? [t.stuff] : []), all = [...bodies, ...(later ? [later.body] : [])].map(b => b.stuff); if (!all.length && !thrown.length && !pile) return { grip: null };
  return {
    yard: { ...(pile && { blocks: blocks.map(({ low, high }) => ({ low: frame.spot(low), high: frame.spot(high) })) }), made: [...new Set([...all, ...thrown])].map(s => frame.kinds.indexOf(s)), grain: shapes ?? { fine: FINE * cell, rough: ROUGH * cell }, things: bodies.map(b => stand(b, frame)),
      ...(pile && { pile: { kind: frame.kinds.indexOf(pile.stuff), finest: cell, blocks: pile.blocks.map(({ low, high }) => ({ low: frame.spot(low), high: frame.spot(high) })) } }) },
    ...(pile && jet && { sows: () => ({ source: 0, at: frame.spot(jet.at), radius: jet.radius, speed: jet.speed, seconds: 1 / 60 }) }),
    grip: held ? grip(held, bodies[held.body]!, frame, cell) : null, falls: f => later && f === later.frame ? stand(later.body, frame) : null,
  };
}
/** До какого размера дробить тело у места удара и вдали от него, в клетках: мельче полуклетки вода осколка не почувствует, крупнее полутора – не увидит трещины. */
const FINE = 0.6, ROUGH = 1.6;

/** Внутри ли тела точка; at – от его середины. */
const within = ({ half, radius }: Body, at: Vec3) => half ? at.every((v, a) => Math.abs(v) < half[a]!) : Math.hypot(...at) < radius!;

/** Налитое. Там, где уже стоит тело или стекло (dry), его нет. */
function poured({ depth, wide: column }: NonNullable<Recipe["liquid"]>, wide: Vec3, edge: number, size: number, dry: (at: Vec3) => boolean): Float32Array {
  if (!depth) return new Float32Array(0);
  const all = block([edge, size, edge], [edge + Math.min(wide[0], (column ?? wide[0]) + size / 2), size + depth, edge + wide[2]], size, [0, 0, 0], dice(5)), fill: number[] = [];
  for (let p = 0; p < all.length; p += 6) if (!dry([all[p]!, all[p + 1]!, all[p + 2]!])) for (let k = 0; k < 6; k++) fill.push(all[p + k]!);
  return new Float32Array(fill);
}

/** Держат за середину. Водить можно так, чтобы тело не задело сосуд. */
function grip({ body, down, course }: NonNullable<Recipe["held"]>, { half, at: middle }: Body, { spot, wide, high }: Frame, size: number): Grip {
  const h = half!, at = spot(middle), gap = 0.1 * size, low = spot([h[0] + gap, h[1] + gap, h[2] + gap]), top = spot([wide[0] - h[0] - gap, high - size - h[1] - gap, wide[2] - h[2] - gap]);
  return { who: body, at, to: [at[0], at[1] - down, at[2]], half: h, low, high: top, ...(course ? { course } : {}) };
}
