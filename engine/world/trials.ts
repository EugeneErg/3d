import { spoutOf } from "../laws/flow";
import { paddle } from "../laws/waves";
import { ALUMINIUM, BALL, DYED, type Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Body, Recipe, Top } from "./recipe";
import type { Tool } from "./scene";
import { EARTH, PER_CELL, ROOM } from "./usual";

// Опыты с выбором: рецепт зависит от вещества, огня или числа частиц. Вещество здесь не называют: все температуры – от его паспорта.

/** Бак 1,8 × 1,1 × 0,8 м со столбом воды такой ширины и высоты. */
function tank(name: string, particles: number, wide: number, depth: number, stuff?: Substance): Recipe {
  const cell = Math.cbrt(PER_CELL * wide * depth * 0.8 / particles), box = [1.8, 1.1, 0.8].map(v => Math.round(v / cell) * cell) as Vec3;
  return {
    name, vessel: box, cell, around: 0, above: 0, pane: { thick: 0.01 }, liquid: { ...(stuff ? { stuff } : {}), warmth: ROOM, depth, wide }, topSpeed: 4, sweeps: Math.round(46 * Math.max(1, Math.round(1.8 / cell) / 53)),
    view: { look: [box[0] / 2 + cell, 0.36 + cell, box[2] / 2 + cell], distance: 2.9, turn: 0.55, tilt: 0.36 },
  };
}
/** Столб рушится. */
export const wave = (particles: number) => tank("Волна", particles, 0.62, 0.8);
/** Налито ровно и должно остаться неподвижным. */
export const calm = (particles: number) => tank("Покой", particles, 1.8, 0.4);

/** Опыт Мартина и Мойса, 1952: столб вдвое выше своей ширины, 40 на 80 см. До дальней стенки – четыре с половиной ширины. */
export const dam = (particles: number, stuff?: Substance) => tank("Плотина", particles, 0.4, 0.8, stuff);

/** Столбик 4 × 6 см растекается по дну жёлоба. Желобов сколько веществ, вода первая. */
export function spread(stuffs: readonly Substance[], cell = 0.004): Recipe {
  const lane = Math.round(0.048 / cell) * cell, step = lane + cell, [first, ...rest] = stuffs, long = 0.24, tall = 0.068, column = 0.04, deep = 0.06;
  return {
    name: "Растекание", hint: "Столбики 4 × 6 см: от дальней стенки к ближней – вода, масло, глицерин, мёд. Через полсекунды мёд должен пройти около 11 см: так растекается густое в опытах (Хапперт, 1982).", vessel: [long, tall, stuffs.length * step - cell], cell, around: 0, above: 0, pane: { thick: 0.002 }, liquid: { stuff: first!, warmth: ROOM, depth: 0 }, topSpeed: 1.1,
    pours: stuffs.map((stuff, k) => ({ stuff, low: [0, 0, k * step] as Vec3, high: [column, deep, k * step + lane] as Vec3 })), blocks: rest.map((_, k) => ({ low: [0, 0, k * step + lane] as Vec3, high: [long, tall, k * step + lane] as Vec3 })),
    view: { look: [long / 2 + cell, 0.02, stuffs.length * step / 2], distance: 0.52, turn: 0.5, tilt: 0.75 },
  };
}

/** Два бруска 24 × 8 × 8 см летят навстречу; across – второй стоит поперёк. Тяжесть выбирают в меню. */
export const bars = (one: Substance, two: Substance, speed: number, across: boolean): Recipe => ({
  name: "Два бруска", hint: "Столкнуть ещё раз – «Заново». Что, как быстро и при какой тяжести – в меню.", vessel: [0.96, 0.6, 0.72], cell: 0.03, around: 1, above: 0, top: "lid", pane: { thick: 0.01 }, shapes: { fine: 0.022, rough: 0.035, roof: true },
  bodies: [{ stuff: one, half: [0.12, 0.04, 0.04], at: [0.21, 0.31, 0.36], speed: [speed, 0, 0] }, { stuff: two, half: across ? [0.04, 0.04, 0.12] : [0.12, 0.04, 0.04], at: [0.75, 0.33, 0.36], speed: [-speed, 0, 0] }],
  view: { distance: 1.3, turn: 0.25, tilt: 0.22, look: [0.54, 0.28, 0.42] },
});

/** Кастрюля 30 × 30 см на плите. Без крышки ведём воздух ещё на четверть метра выше края: там и виден пар. */
export function pot(stuff: Substance, outside: number, warmth: number, stove: number, top: Top = "open"): Recipe {
  const cell = 0.0125, shut = top === "lid", brim = shut ? 24 : 18, around = shut ? 0 : 7, middle = 0.15 + (around + 1) * cell;
  return {
    name: "Кастрюля", vessel: [0.3, brim * cell, 0.3], cell, around, above: shut ? 0 : 22, top, pane: { thick: 0.004, warmth: stove ? ROOM : warmth }, base: { stuff: ALUMINIUM, thick: 0.005, warmth }, stove, outside,
    liquid: { stuff, warmth, depth: 0.125 }, topSpeed: 3, view: { look: [middle, shut ? 0.12 : 0.19, middle], distance: shut ? 0.72 : 0.95, turn: 0.5, tilt: 0.35 },
  };
}

export type Case = "melt" | "freeze" | "dip" | "pour" | "drop";
/** Одни и те же опыты с любым веществом: растопить, заморозить, окунуть холодное, налить на холодное, бросить кусок. */
export function forge(stuff: Substance, what: Case): Recipe {
  const { melts, boils } = stuff, cell = 0.005, at = (y: number): Vec3 => [10 * cell, y * cell, 10 * cell], box = (x: number, y: number): Vec3 => [x * cell, y * cell, x * cell];
  // Чуть горячее плавления; холодный металл – комнатный, а если вещество плавится холоднее комнаты – остуженный жидким азотом до 100 К. Холоднее нельзя: на нём сжижался бы сам воздух.
  const warm = melts * 1.005, hot = melts * 1.15, cold = melts > 1.3 * ROOM ? ROOM : 100;
  // Плита, на которой тает, горячее плавления, но далека от кипения: иначе пар подбрасывал бы кусок. Толстой плите есть откуда брать тепло и куда его девать.
  const plate = Math.min(melts + 80, 0.5 * (melts + boils)), full = { stuff, depth: 12 * cell }, thin = 0.005, thick = 0.05;
  const lump = (half: Vec3, y: number, warmth: number, of = stuff): Body => ({ stuff: of, half, at: at(y), warmth });
  const usual = { name: "Застывание", vessel: [0.1, 0.08, 0.1] as Vec3, cell, around: 4, above: 8, topSpeed: 1.5, view: { look: [0.075, 0.045, 0.075] as Vec3, distance: 0.27, turn: 0.5, tilt: 0.42 } };
  const walls = (base: number, pane: number, deep: number) => ({ base: { stuff: ALUMINIUM, thick: deep, warmth: base }, pane: { thick: 0.004, warmth: pane } });
  switch (what) {
    case "melt": return { ...usual, ...walls(plate, ROOM, thick), liquid: { stuff, warmth: melts * 0.95 }, bodies: [lump(box(6, 3), 3, melts * 0.95)] };
    case "freeze": return { ...usual, ...walls(cold, warm, thick), liquid: { ...full, warmth: warm } };
    case "pour": return { ...usual, ...walls(cold, ROOM, thick), liquid: { stuff, warmth: warm }, jet: { at: at(21.5), radius: 0.0045, speed: 0.8 }, spare: 0.1875, topSpeed: 2 };
    case "drop": return { ...usual, ...walls(hot, hot, thin), liquid: { ...full, warmth: hot }, later: { frame: 30, body: lump(box(4, 3), 17, melts * 0.7) } };
    // Холодный брусок висит над жидкостью; его держат и ведут.
    case "dip": return { ...usual, ...walls(warm, warm, thin), above: 14, liquid: { ...full, warmth: warm }, bodies: [lump(box(3, 6.5), 20.5, cold, ALUMINIUM)], held: { body: 0, down: 9 * cell }, view: { ...usual.view, look: [0.075, 0.06, 0.075], distance: 0.33 } };
  }
}

/** Как две жидкости стоят вначале: вторая снизу, сверху или рядом с первой. */
export type Stand = "under" | "over" | "beside";
/** Две жидкости в баке 30 × 24 × 12 см. lighter – во сколько раз вторая плотнее первой; null – как в жизни. */
export function duo(one: Substance, two: Substance, ratio: number | null, stand: Stand): Recipe {
  const box: Vec3 = [0.3, 0.24, 0.12], deep = 0.15, half = deep / 2, other: Substance = { ...two, name: `${two.name}, вторая`, ...(ratio === null ? {} : { density: one.density * ratio, packs: two.packs * one.density * ratio / two.density }) };
  const all: [Vec3, Vec3] = stand === "beside" ? [[0, 0, 0], [box[0] / 2, deep, box[2]]] : stand === "under" ? [[0, half, 0], [box[0], deep, box[2]]] : [[0, 0, 0], [box[0], half, box[2]]];
  const rest: [Vec3, Vec3] = stand === "beside" ? [[box[0] / 2, 0, 0], [box[0], deep, box[2]]] : stand === "under" ? [[0, 0, 0], [box[0], half, box[2]]] : [[0, half, 0], [box[0], deep, box[2]]];
  const pour = (title: string, stuff: Substance): Tool => ({ title, kind: "pour", stuff, radius: 0.01, speed: spoutOf(stuff, ROOM, 0.01, 0.073, EARTH), warmth: ROOM });
  return {
    name: "Две жидкости", hint: "Водите пальцем: перемешается. Масло с водой потом разойдутся, молоко и краска – нет.", vessel: box, cell: 0.0075, above: 10, liquid: { stuff: one, warmth: ROOM, depth: 0 }, spare: 2.5,
    pours: [{ stuff: one, low: all[0], high: all[1] }, { stuff: other, low: rest[0], high: rest[1] }], topSpeed: 2.5, tools: [pour("Лить первую", one), pour("Лить вторую", other)],
    view: { look: [0.19, 0.1, 0.1], distance: 0.62, turn: 2.7, tilt: 0.16 },
  };
}

/** Шар в столбе жидкости 20 × 20 × 28 см. packs – его плотность, кг/м³. Легче жидкости – стоит на дне, тяжелее – у самого верха: сразу видно, куда поедет. */
export function ball(stuff: Substance, packs: number): Recipe {
  const wide = 0.2, depth = 0.28, radius = 0.025, gap = 0.015, made = BALL(packs), y = packs < stuff.density ? radius + gap : depth - radius - gap;
  return {
    name: "Шар в жидкости", hint: "Плотнее жидкости – тонет, легче – всплывает. «Бросить» – ещё один такой же. Палец толкает воду.", vessel: [wide, 0.34, wide], cell: 0.01, above: 8, liquid: { stuff, warmth: ROOM, depth }, spare: 0.5, topSpeed: 2.5,
    bodies: [{ stuff: made, radius, at: [wide / 2, y, wide / 2] }], tools: [{ title: "Бросить шар", kind: "throw", stuff: made, radius, speed: 1, warmth: ROOM }],
    view: { look: [0.14, 0.17, 0.14], distance: 0.72, turn: 2.7, tilt: 0.16 },
  };
}

/** Сколько метров воды ветер разгонял волну, прежде чем она вошла в бассейн. */
export const FETCH = 100;
/** Волновой бассейн: слева плита гонит волны, какие такой ветер нагнал бы на ста метрах пруда, справа берег, сверху тот же ветер. Сам бассейн для разгона короток: своя рябь в нём мельче клетки. */
export function gale(speed: number): Recipe {
  const long = 3.6, wide = 0.25, cell = 0.025, depth = 0.4, edge = 0.15, thick = 0.1, steps = 20, shore = long - steps * 0.05, x = 3 * thick, wave = speed ? paddle(speed, FETCH, depth, EARTH) : () => 0;
  return {
    name: "Ветер и шторм", hint: "Слева плита гонит волны, какие этот ветер нагнал бы на ста метрах пруда, справа берег. Гребни и брызги срывает ветер в самом бассейне.", vessel: [long, depth + edge, wide], cell, around: 2, above: 12, pane: { thick: 0.01 }, liquid: { stuff: DYED, warmth: ROOM, depth }, topSpeed: 4, wind: [speed, 0, 0],
    blocks: Array.from({ length: steps }, (_, k) => ({ low: [shore + k * 0.05, 0, 0] as Vec3, high: [shore + (k + 1) * 0.05, (k + 1) * cell, wide] as Vec3 })),
    bodies: [{ stuff: ALUMINIUM, half: [thick, (depth + edge) / 2, wide / 2], at: [x, (depth + edge) / 2, wide / 2] }], held: { body: 0, down: 0, course: t => [wave(t), 0, 0] },
    view: { look: [2.1, 0.3, wide / 2], distance: 3, turn: 1, tilt: 0.28 },
  };
}
