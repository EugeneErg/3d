import type { Substance } from "./substance.ts";
import type { Pool, StiffBody, Tool } from "./stiff.ts";
import { granite, ice, sand, steel as rigidSteel, wood } from "./stiff.ts";
import { hardened, rubber, steel } from "./substance.ts";
import type { Vector } from "./vector.ts";

export type Shape =
  | { readonly kind: "box"; readonly half: Vector }
  | { readonly kind: "ball"; readonly radius: number };

export interface Body {
  readonly substance: Substance;
  readonly shape: Shape;
  readonly centre: Vector;
  readonly velocity: Vector;
  /** Kelvin. */
  readonly temperature: number;
  /** A heap of separate grains rather than one piece. */
  readonly broken?: boolean;
}

/** Gravity has no direction of its own: it comes from planets. */
export interface Planet {
  readonly centre: Vector;
  /** G * mass, m^3/s^2 */
  readonly pull: number;
}

export interface AnyScene {
  readonly title: string;
  readonly hint: string;
  /** Inner size of the vessel, metres. */
  readonly vessel: Vector;
  readonly planets: readonly Planet[];
  /** How many times faster than in nature heat spreads: otherwise ice on a hot plate melts for minutes. */
  readonly heatPace: number;
}

/** Matter that bends and flows: rubber, hot steel. */
export interface SoftScene extends AnyScene {
  readonly kind: "soft";
  /** Size of a grid cell, metres. */
  readonly grain: number;
  readonly bodies: readonly Body[];
}

/** Matter that is whole until it breaks, grains, and water. */
export interface StiffScene extends AnyScene {
  readonly kind: "stiff";
  readonly bodies: readonly StiffBody[];
  readonly pools: readonly Pool[];
  /** Size of a cell of the water grid, metres. Absent: there is no water. */
  readonly waterCell?: number;
  /** Water leaves through the floor. */
  readonly drain?: boolean;
  readonly tools?: readonly Tool[];
}

export type Scene = SoftScene | StiffScene;

const rest: Vector = [0, 0, 0];
const warm = 293;
const box = (substance: Substance, centre: Vector, half: Vector, temperature = warm): Body =>
  ({ substance, shape: { kind: "box", half }, centre, velocity: rest, temperature });
export const ball = (substance: Substance, centre: Vector, radius: number, velocity = rest, temperature = warm): Body =>
  ({ substance, shape: { kind: "ball", radius }, centre, velocity, temperature });

const earth: Planet = { centre: [0, -6.371e6, 0], pull: 9.81 * 6.371e6 ** 2 };
const vessel: Vector = [2, 1.4, 1];

const ground = { planets: [earth], heatPace: 1 } as const;
const pillar: Vector = [0.09, 0.32, 0.12];

export const scenes = {
  blow: {
    kind: "stiff", title: "Удар", ...ground, vessel,
    hint: "Гранит, лёд и сталь с настоящей прочностью. Коснитесь столба: полетит стальной шар, 33 кг, 11 м/с.",
    bodies: [granite, ice, rigidSteel, granite].map((stuff, i): StiffBody => ({ stuff, shape: { kind: "box", half: pillar }, centre: [0.3 + i * 0.47, 0.32, 0.5] })),
    pools: [],
  },
  bridge: {
    kind: "stiff", title: "Мост", ...ground, vessel,
    hint: "Гранитная плита на двух опорах. Коснитесь её: треснет там, где напряжение выше прочности.",
    bodies: [
      { stuff: granite, shape: { kind: "box", half: [0.14, 0.25, 0.18] }, centre: [0.3, 0.25, 0.5] },
      { stuff: granite, shape: { kind: "box", half: [0.14, 0.25, 0.18] }, centre: [1.7, 0.25, 0.5] },
      { stuff: granite, shape: { kind: "box", half: [0.86, 0.045, 0.16] }, centre: [1, 0.546, 0.5] },
    ],
    pools: [],
  },
  sand: {
    kind: "stiff", title: "Песок", ...ground, vessel: [1.5, 1, 0.9],
    hint: "Каждое зерно считается отдельно. Бросьте в песок шар: он уйдёт внутрь, а зёрна разлетятся.",
    bodies: [{ stuff: sand, shape: { kind: "grains", half: [0.27, 0.26, 0.45], radius: 0.0165 }, centre: [0.27, 0.262, 0.45] }],
    pools: [],
  },
  ice: {
    kind: "stiff", title: "Лёд", planets: [earth], heatPace: 20, vessel: [1, 0.7, 0.8], waterCell: 0.025, drain: true,
    hint: "Ледяная плита, −30°. Включите струю и касайтесь льда, чтобы навести её. Тепло идёт в 20 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: granite, shape: { kind: "box", half: [0.07, 0.1, 0.25] }, centre: [0.18, 0.1, 0.4], temperature: 273, fixed: true },
      { stuff: granite, shape: { kind: "box", half: [0.07, 0.1, 0.25] }, centre: [0.82, 0.1, 0.4], temperature: 273, fixed: true },
      { stuff: ice, shape: { kind: "crystals", half: [0.34, 0.055, 0.24], grain: 0.05 }, centre: [0.5, 0.255, 0.4], temperature: 243 },
    ],
    pools: [],
    tools: [
      { title: "Горячая струя, 95°", jet: { temperature: 368, radius: 0.02, speed: 2.5 } },
      { title: "Холодная вода, 1°", jet: { temperature: 274, radius: 0.02, speed: 1.5 } },
      { title: "Разморозка, воздух 200°", air: { temperature: 473, touch: 120 } },
    ],
  },
  melt: {
    kind: "stiff", title: "Таяние", planets: [earth], heatPace: 10, vessel: [0.9, 0.7, 0.8], waterCell: 0.025,
    hint: "Лёд, 25 кг, на стальной плите в 700°. Тепло идёт в 10 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.33, 0.05, 0.28] }, centre: [0.45, 0.05, 0.4], temperature: 973, fixed: true },
      { stuff: ice, shape: { kind: "box", half: [0.15, 0.15, 0.15] }, centre: [0.45, 0.255, 0.4], temperature: 263 },
    ],
    pools: [],
  },
  water: {
    kind: "stiff", title: "Вода", ...ground, vessel: [1.02, 0.68, 0.612], waterCell: 0.034,
    hint: "Лёд, сосна и гранит в одной воде. Всплывают и тонут сами: закон Архимеда нигде не записан.",
    bodies: [
      { stuff: ice, shape: { kind: "box", half: [0.1, 0.08, 0.1] }, centre: [0.2, 0.45, 0.3], temperature: 268 },
      { stuff: wood, shape: { kind: "box", half: [0.14, 0.05, 0.08] }, centre: [0.52, 0.45, 0.3] },
      { stuff: granite, shape: { kind: "box", half: [0.08, 0.08, 0.08] }, centre: [0.84, 0.45, 0.3] },
    ],
    pools: [{ centre: [0.51, 0.153, 0.306], half: [0.51, 0.153, 0.306], temperature: 288 }],
  },
  // Charpy's test: the same bars, supports and blows, only temperature differs.
  temper: {
    title: "Одна сталь",
    hint: "Одна и та же сталь и одинаковый удар. Слева −196°: лопается. Посередине 20°: гнётся. Справа 1200°: оседает сама.",
    kind: "soft", vessel: [2, 1, 1.2], grain: 0.05, planets: [earth], heatPace: 1,
    bodies: [77, warm, 1473].flatMap((t, i) => {
      const x = 0.4 + i * 0.6;
      return [
        box(hardened, [x, 0.15, 0.2], [0.1, 0.15, 0.075]), box(hardened, [x, 0.15, 1], [0.1, 0.15, 0.075]),
        box(steel, [x, 0.375, 0.6], [0.1, 0.075, 0.5], t), ball(hardened, [x, 0.75, 0.6], 0.1, [0, -8, 0]),
      ];
    }),
  },
  rubber: {
    kind: "soft", title: "Резина", ...ground, vessel: [1.5, 1.2, 0.9], grain: 0.05,
    hint: "Резина по-настоящему мягкая, поэтому считается как упругое тело. Коснитесь её.",
    bodies: [box(rubber, [0.45, 0.3, 0.45], [0.15, 0.3, 0.15]), ball(rubber, [1.05, 0.7, 0.45], 0.18)],
  },
} as const satisfies Record<string, Scene>;

export type SceneId = keyof typeof scenes;
