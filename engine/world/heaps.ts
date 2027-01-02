import { PINE, STEEL, type Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Recipe } from "./recipe";
import type { Tool } from "./scene";
import { ROOM } from "./usual";

// Сцены с сыпучим.
/** Сыпать тонкой струйкой туда, куда показали. */
const sift = (stuff: Substance): Tool => ({ title: "Сыпать", kind: "pour", stuff, warmth: ROOM, radius: 0.015, speed: 0.5 });

const ball = (title: string, stuff: Substance, radius: number, speed = 3): Tool => ({ title: `${title} шар ${radius * 200} см`, kind: "throw", stuff, radius, speed, warmth: ROOM });

/** Столб посреди ящика оседает в кучу. Склон у неё такой, какой держат сами зёрна. high – высота столба, thick – половина ширины, wide – ящик, cell – шаг, с каким помним высоту. */
export function heap(stuff: Substance, { high = 0.24, thick = 0.13, wide = 0.9, cell = 0.0075 } = {}): Recipe {
  const low = wide / 2 - thick, up = wide / 2 + thick;
  return {
    name: "Куча", hint: "Столб оседает в кучу и замирает. Бросьте в неё шар – останется вмятина с валом – или подсыпьте пальцем.", vessel: [wide, 0.12, wide], cell, above: 54, around: 4,
    pile: { stuff, blocks: [{ low: [low, 0, low], high: [up, high, up] }] }, tools: [ball("Стальной", STEEL, 0.025), ball("Стальной", STEEL, 0.04), ball("Сосновый", PINE, 0.04), sift(stuff)],
    view: { look: [wide / 2, 0.06, wide / 2], distance: 1.25, turn: 0.6, tilt: 0.38 },
  };
}

/** Обвал из опыта Rousseau и др., 2022: лоток шириной 6 см, на дне два сантиметра тех же зёрен, слева столб 11 × 22 см, стенку перед ним убрали. Мерка – докуда он доехал. */
export function slump(stuff: Substance): Recipe {
  const long = 0.8, wide = 0.06, bed = 0.02, high = 0.11, deep = 0.22;
  return {
    name: "Обвал", hint: "Стенку перед столбом убрали. В опыте со стеклянными шариками он доезжает на 18 см.", vessel: [long, 0.16, wide], cell: 0.005, around: 6,
    pile: { stuff, blocks: [{ low: [0, 0, 0], high: [long, bed, wide] }, { low: [0, bed, 0], high: [deep, bed + high, wide] }] }, tools: [ball("Стальной", STEEL, 0.02, 2), sift(stuff)],
    view: { look: [long / 2, 0.06, wide / 2], distance: 1, turn: 0.35, tilt: 0.25 },
  };
}

/** Насыпать тонкой струйкой сверху: склон выходит под углом, который и зовут углом откоса. */
export function strew(stuff: Substance): Recipe {
  const wide = 0.5;
  return {
    name: "Насыпать", hint: "Струйка сыплется сама. Куча растёт и всё время осыпается до своего угла: шарики 24°, пшеница 28°, песок 35°, щебень 40°.", vessel: [wide, 0.12, wide], cell: 0.0075, above: 40, around: 6,
    pile: { stuff, blocks: [] }, jet: { at: [wide / 2, 0.27, wide / 2], radius: 0.015, speed: 0.5 }, tools: [ball("Стальной", STEEL, 0.025), sift(stuff)],
    view: { look: [wide / 2, 0.07, wide / 2], distance: 0.9, turn: 0.6, tilt: 0.3 },
  };
}

/** Песочные часы: полка с квадратным окошком, сверху насыпано. Расход у зёрен не зависит от того, сколько их наверху, – поэтому часы и ходят ровно. Вода – для сравнения. */
export function glass(stuff: Substance): Recipe {
  const loose = !!stuff.heaps, cell = loose ? 0.005 : 0.0125, wide = 0.25, shelf = 0.25, hole = loose ? 0.03 : 0.05, high = 0.1625, a = (wide - hole) / 2, b = (wide + hole) / 2, top = shelf + (loose ? 0.01 : cell), column = { stuff, low: [0, top, 0] as Vec3, high: [wide, top + high, wide] as Vec3 };
  return {
    name: "Песочные часы", hint: "Сверху остаётся воронка, снизу растёт куча. Вода вытекала бы всё медленнее, зёрна – всё время одинаково.", vessel: [wide, top + high + 0.05, wide], cell,
    blocks: [{ low: [0, shelf, 0], high: [wide, top, a] }, { low: [0, shelf, b], high: [wide, top, wide] }, { low: [0, shelf, a], high: [a, top, b] }, { low: [b, shelf, a], high: [wide, top, b] }],
    ...(loose ? { pile: { stuff, blocks: [column] }, tools: [sift(stuff)], above: 40, around: 6 } : { liquid: { stuff, warmth: ROOM, depth: 0 }, pours: [column], topSpeed: 2.5 }),
    view: { look: [wide / 2, 0.24, wide / 2], distance: 1.05, turn: 0.5, tilt: 0.12 },
  };
}
