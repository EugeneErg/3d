import { PINE, STEEL, type Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Recipe } from "./recipe";
import type { Tool } from "./scene";
import { ROOM } from "./usual";

// Сцены с сыпучим. Ящики закрыты: тяжесть меняют на ходу, и песок пересыпается на стену или на крышку.
const CLOSED = { top: "lid", above: 0, shapes: { fine: 0.03, rough: 0.05, roof: true } } satisfies Partial<Recipe>;
/** Сыпать тонкой струйкой туда, куда показали. */
const sift = (stuff: Substance): Tool => ({ title: "Сыпать", kind: "pour", stuff, warmth: ROOM, radius: 0.015, speed: 0.5 });

const ball = (title: string, stuff: Substance, radius: number, speed = 3): Tool => ({ title: `${title} шар ${radius * 200} см`, kind: "throw", stuff, radius, speed, warmth: ROOM });

/** Столб посреди ящика оседает в кучу. Склон у неё такой, какой держат сами зёрна. high – высота столба, thick – половина ширины, wide – ящик, cell – шаг, с каким помним высоту. */
export function heap(stuff: Substance, { high = 0.18, thick = 0.13, wide = 0.9, cell = 0.0075 } = {}): Recipe {
  const low = wide / 2 - thick, up = wide / 2 + thick;
  return {
    name: "Куча", hint: "Столб оседает в кучу и замирает. Бросьте в неё шар – останется вмятина с валом – или подсыпьте пальцем. Поменяйте «Тяжесть»: песок пересыплется на стену или на крышку.", vessel: [wide, 0.42, wide], cell, around: 4, ...CLOSED,
    pile: { stuff, blocks: [{ low: [low, 0, low], high: [up, high, up] }] }, tools: [ball("Стальной", STEEL, 0.025), ball("Стальной", STEEL, 0.04), ball("Сосновый", PINE, 0.04), sift(stuff)],
    view: { look: [wide / 2, 0.17, wide / 2], distance: 1.45, turn: 0.6, tilt: 0.38 },
  };
}

/** Обвал из опыта Rousseau и др., 2022: лоток шириной 6 см, на дне два сантиметра тех же зёрен, слева столб 11 × 22 см, стенку перед ним убрали. Мерка – докуда он доехал. */
export function slump(stuff: Substance): Recipe {
  const long = 0.8, wide = 0.06, bed = 0.02, high = 0.11, deep = 0.22;
  return {
    name: "Обвал", hint: "Стенку перед столбом убрали. В опыте со стеклянными шариками он доезжает на 18 см.", vessel: [long, 0.3, wide], cell: 0.005, around: 6, ...CLOSED,
    pile: { stuff, blocks: [{ low: [0, 0, 0], high: [long, bed, wide] }, { low: [0, bed, 0], high: [deep, bed + high, wide] }] }, tools: [ball("Стальной", STEEL, 0.02, 2), sift(stuff)],
    view: { look: [long / 2, 0.13, wide / 2], distance: 1.1, turn: 0.35, tilt: 0.25 },
  };
}

/** Насыпать тонкой струйкой сверху: склон выходит под углом, который и зовут углом откоса. */
export function strew(stuff: Substance): Recipe {
  const wide = 0.5;
  return {
    name: "Насыпать", hint: "Струйка сыплется сама. Куча растёт и всё время осыпается до своего угла: шарики 24°, пшеница 28°, песок 35°, щебень 40°.", vessel: [wide, 0.33, wide], cell: 0.0075, around: 4, ...CLOSED,
    pile: { stuff, blocks: [] }, jet: { at: [wide / 2, 0.27, wide / 2], radius: 0.015, speed: 0.5 }, tools: [ball("Стальной", STEEL, 0.025), sift(stuff)],
    view: { look: [wide / 2, 0.14, wide / 2], distance: 0.95, turn: 0.6, tilt: 0.3 },
  };
}

/** Насыпать на платформу: куча растёт, пока её подошва не дойдёт до края, а потом весь излишек ссыпается вниз – на вторую, и с той на пол. */
export function tower(stuff: Substance): Recipe {
  const wide = 0.6, thick = 0.01, square = (half: number, low: number) => ({ low: [wide / 2 - half, low, wide / 2 - half] as Vec3, high: [wide / 2 + half, low + thick, wide / 2 + half] as Vec3 });
  return {
    name: "Платформы", hint: "Куча на верхней растёт, пока не займёт её до края. Дальше всё лишнее ссыпается на нижнюю, с неё – на пол. Подсыпьте сбоку пальцем или бросьте шар.", vessel: [wide, 0.5, wide], cell: 0.0075, around: 4, ...CLOSED,
    blocks: [square(0.0825, 0.27), square(0.165, 0.13)], pile: { stuff, blocks: [] }, jet: { at: [wide / 2, 0.44, wide / 2], radius: 0.015, speed: 0.5 }, tools: [sift(stuff), ball("Стальной", STEEL, 0.025)],
    view: { look: [wide / 2, 0.2, wide / 2], distance: 1.25, turn: 0.6, tilt: 0.22 },
  };
}

/** Песочные часы: полка с квадратным окошком, сверху насыпано. Расход у зёрен не зависит от того, сколько их наверху, – поэтому часы и ходят ровно. Вода – для сравнения. */
export function glass(stuff: Substance): Recipe {
  const loose = !!stuff.heaps, cell = loose ? 0.005 : 0.0125, wide = 0.25, shelf = 0.25, hole = loose ? 0.03 : 0.05, high = 0.1625, a = (wide - hole) / 2, b = (wide + hole) / 2, top = shelf + (loose ? 0.01 : cell), column = { stuff, low: [0, top, 0] as Vec3, high: [wide, top + high, wide] as Vec3 };
  return {
    name: "Песочные часы", hint: "Сверху остаётся воронка, снизу растёт куча. Вода вытекала бы всё медленнее, зёрна – всё время одинаково. Тяжесть «Вверх» переворачивает часы.", vessel: [wide, top + high + 0.05, wide], cell,
    blocks: [{ low: [0, shelf, 0], high: [wide, top, a] }, { low: [0, shelf, b], high: [wide, top, wide] }, { low: [0, shelf, a], high: [a, top, b] }, { low: [b, shelf, a], high: [wide, top, b] }],
    ...(loose ? { pile: { stuff, blocks: [column] }, tools: [sift(stuff)], around: 6, ...CLOSED } : { liquid: { stuff, warmth: ROOM, depth: 0 }, pours: [column], topSpeed: 2.5 }),
    view: { look: [wide / 2, 0.24, wide / 2], distance: 1.05, turn: 0.5, tilt: 0.12 },
  };
}
