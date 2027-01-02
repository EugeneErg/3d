import type { Substance } from "../matter/substances";
import type { Recipe } from "./recipe";
import type { Tool } from "./scene";
import { ROOM } from "./usual";

// Сцены с сыпучим.
/** Сыпать тонкой струйкой туда, куда показали. */
const sift = (stuff: Substance): Tool => ({ title: "Сыпать", kind: "pour", stuff, warmth: ROOM, radius: 0.015, speed: 0.5 });

/** Столб посреди ящика рассыпается в кучу. Склон у неё такой, какой держат сами зёрна. high – высота столба, thick – половина ширины, wide – ящик. */
export function heap(stuff: Substance, { high = 0.16, thick = 0.1, wide = 0.7, cell = 0.0125 } = {}): Recipe {
  const low = wide / 2 - thick, up = wide / 2 + thick;
  return {
    name: "Куча", hint: "Столб рассыпается и встаёт под своим углом: шарики положе, щебень круче. Пальцем можно разворошить.", vessel: [wide, 0.15, wide], cell, above: 12, topSpeed: 2.5,
    liquid: { stuff, warmth: ROOM, depth: 0 }, pours: [{ stuff, low: [low, 0, low], high: [up, high, up] }],
    tools: [sift(stuff)], spare: 15,
    view: { look: [wide / 2, 0.07, wide / 2], distance: 1.15, turn: 0.6, tilt: 0.3 },
  };
}

/** Обвал из опыта Rousseau и др., 2022: лоток шириной 6 см, на дне два сантиметра тех же зёрен, слева столб 11 × 22 см, стенку перед ним убрали. Мерка – докуда он доехал. */
export function slump(stuff: Substance): Recipe {
  const long = 0.8, wide = 0.06, bed = 0.02, high = 0.11, deep = 0.22;
  return {
    name: "Обвал", hint: "Стенку перед столбом убрали. В опыте со стеклянными шариками он доезжает на 18 см.", vessel: [long, 0.16, wide], cell: 0.01, topSpeed: 2,
    liquid: { stuff, warmth: ROOM, depth: bed }, pours: [{ stuff, low: [0, bed, 0], high: [deep, bed + high, wide] }],
    view: { look: [long / 2, 0.06, wide / 2], distance: 1, turn: 0.35, tilt: 0.25 },
  };
}

/** Насыпать тонкой струйкой сверху: склон выходит под углом, который и зовут углом откоса. */
export function strew(stuff: Substance): Recipe {
  const wide = 0.5;
  return {
    name: "Насыпать", hint: "Струйка сыплется сама. Куча растёт и всё время осыпается до своего угла: шарики 24°, пшеница 28°, песок 35°, щебень 40°.", vessel: [wide, 0.12, wide], cell: 0.0125, above: 14, topSpeed: 2.5,
    liquid: { stuff, warmth: ROOM, depth: 0 }, jet: { at: [wide / 2, 0.27, wide / 2], radius: 0.015, speed: 0.5 }, spare: 5,
    view: { look: [wide / 2, 0.07, wide / 2], distance: 0.9, turn: 0.6, tilt: 0.22 },
  };
}

/** Песочные часы: полка с квадратным окошком 5 × 5 см, сверху насыпано. Расход у зёрен не зависит от того, сколько их наверху, – поэтому часы и ходят ровно. */
export function glass(stuff: Substance): Recipe {
  const cell = 0.0125, wide = 20 * cell, shelf = 20 * cell, hole = 4 * cell, high = 13 * cell, a = (wide - hole) / 2, b = (wide + hole) / 2, top = shelf + cell;
  return {
    name: "Песочные часы", hint: "Сверху остаётся воронка, снизу растёт куча. Вода вытекала бы всё медленнее, зёрна – всё время одинаково.", vessel: [wide, top + high + 4 * cell, wide], cell, topSpeed: 2.5,
    blocks: [{ low: [0, shelf, 0], high: [wide, top, a] }, { low: [0, shelf, b], high: [wide, top, wide] }, { low: [0, shelf, a], high: [a, top, b] }, { low: [b, shelf, a], high: [wide, top, b] }],
    liquid: { stuff, warmth: ROOM, depth: 0 }, pours: [{ stuff, low: [0, top, 0], high: [wide, top + high, wide] }],
    view: { look: [wide / 2, 0.24, wide / 2], distance: 1.05, turn: 0.5, tilt: 0.12 },
  };
}
