import type { Substance } from "./substance.ts";
import { hardened, ice, rubber, sand, steel, stone } from "./substance.ts";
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

export interface Scene {
  readonly title: string;
  readonly hint: string;
  /** Inner size of the vessel, metres. */
  readonly vessel: Vector;
  /** Size of a grid cell, metres. */
  readonly grain: number;
  readonly planets: readonly Planet[];
  /** How many times faster than in nature heat spreads: otherwise ice on a hot plate melts for an hour. */
  readonly heatPace: number;
  readonly bodies: readonly Body[];
}

const rest: Vector = [0, 0, 0];
const warm = 293;
const box = (substance: Substance, centre: Vector, half: Vector, temperature = warm): Body =>
  ({ substance, shape: { kind: "box", half }, centre, velocity: rest, temperature });
export const ball = (substance: Substance, centre: Vector, radius: number, velocity = rest, temperature = warm): Body =>
  ({ substance, shape: { kind: "ball", radius }, centre, velocity, temperature });

const earth: Planet = { centre: [0, -6.371e6, 0], pull: 9.81 * 6.371e6 ** 2 };
const vessel: Vector = [2, 1.4, 1];

export const scenes = {
  row: {
    title: "Четыре вещества",
    hint: "Камень, лёд, сталь и резина одинаковой формы. Коснитесь бруска: в него полетит стальной шар.",
    vessel, grain: 0.05, planets: [earth], heatPace: 1,
    bodies: [stone, ice, steel, rubber].map((s, i) => box(s, [0.3 + i * 0.47, 0.3, 0.5], [0.1, 0.3, 0.125], s === ice ? 260 : warm)),
  },
  // Charpy's test: the same bars, supports and blows, only temperature differs.
  temper: {
    title: "Одна сталь",
    hint: "Одна и та же сталь и одинаковый удар. Слева −196°: лопается. Посередине 20°: гнётся. Справа 1200°: оседает сама.",
    vessel: [2, 1, 1.2], grain: 0.05, planets: [earth], heatPace: 1,
    bodies: [77, warm, 1473].flatMap((t, i) => {
      const x = 0.4 + i * 0.6;
      return [
        box(hardened, [x, 0.15, 0.2], [0.1, 0.15, 0.075]), box(hardened, [x, 0.15, 1], [0.1, 0.15, 0.075]),
        box(steel, [x, 0.375, 0.6], [0.1, 0.075, 0.5], t), ball(hardened, [x, 0.75, 0.6], 0.1, [0, -8, 0]),
      ];
    }),
  },
  melt: {
    title: "Плавление",
    hint: "Ледяной куб на стальной плите в 700°. Тепло идёт в 400 раз быстрее, чем в жизни.",
    vessel: [1.2, 1, 1], grain: 0.05, planets: [earth], heatPace: 400,
    bodies: [box(steel, [0.6, 0.1, 0.5], [0.5, 0.1, 0.4], 973), box(ice, [0.6, 0.4, 0.5], [0.2, 0.2, 0.2], 263)],
  },
  bridge: {
    title: "Мост",
    hint: "Каменная плита на двух стальных опорах. Коснитесь её середины: полетит шар.",
    vessel, grain: 0.05, planets: [earth], heatPace: 1,
    bodies: [
      box(steel, [0.4, 0.25, 0.5], [0.15, 0.25, 0.15]), box(steel, [1.6, 0.25, 0.5], [0.15, 0.25, 0.15]),
      box(stone, [1, 0.6, 0.5], [0.8, 0.1, 0.125]),
    ],
  },
  sand: {
    title: "Песок",
    hint: "Песок держит склон, пока трение сильнее веса. Бросьте в него шар.",
    vessel, grain: 0.05, planets: [earth], heatPace: 1,
    bodies: [{ ...box(sand, [0.3, 0.3, 0.5], [0.3, 0.3, 0.3]), broken: true }],
  },
} as const satisfies Record<string, Scene>;

export type SceneId = keyof typeof scenes;
