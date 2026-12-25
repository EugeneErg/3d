import type { Substance } from "./substance.ts";
import type { Pool, StiffBody, Tool } from "./stiff.ts";
import { granite, ice, iron, sand, steel as rigidSteel, wood } from "./stiff.ts";
import { rubber } from "./substance.ts";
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
  /** No floor, no walls, no air and no light but the sun's. */
  readonly space?: boolean;
  /** The jet stops when there is so much water, litres. */
  readonly mostWater?: number;
  readonly tools?: readonly Tool[];
}

/** A rope between two points that can be dragged. */
export interface RopeScene extends AnyScene {
  readonly kind: "rope";
  readonly from: Vector;
  readonly to: Vector;
  readonly length: number;
  readonly line: number;
  /** A small planet to try instead of the Earth. */
  readonly small: Planet & { readonly radius: number };
}

export type Scene = SoftScene | StiffScene | RopeScene;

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
    kind: "stiff", title: "Песок", ...ground, vessel: [1.3, 0.9, 1.1],
    hint: "Куча уже лежит под своим углом покоя, считать её не нужно. Бросьте шар: просчитаются только те зёрна, которых он коснётся.",
    bodies: [{ stuff: sand, shape: { kind: "heap", slope: 0.5, radius: 0.0082 }, centre: [0.65, 0.25, 0.55] }],
    pools: [],
  },
  ice: {
    kind: "stiff", title: "Лёд", planets: [earth], heatPace: 20, vessel: [0.99, 0.69, 0.81], waterCell: 0.03, mostWater: 130,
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
    kind: "stiff", title: "Таяние", planets: [earth], heatPace: 20, vessel: [0.9, 0.7, 0.8], waterCell: 0.025,
    hint: "Лёд, 25 кг, на стальной плите в 200°. Тепло идёт в 20 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.33, 0.05, 0.28] }, centre: [0.45, 0.05, 0.4], temperature: 473, fixed: true },
      { stuff: ice, shape: { kind: "box", half: [0.15, 0.15, 0.15] }, centre: [0.45, 0.255, 0.4], temperature: 263 },
    ],
    pools: [],
  },
  water: {
    kind: "stiff", title: "Вода", planets: [earth], heatPace: 60, vessel: [1.02, 0.68, 0.612], waterCell: 0.034,
    hint: "Лёд −40°, сосна и гранит в воде 2°. Сначала вода намерзает на лёд, потом он тает. Тепло идёт в 60 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: ice, shape: { kind: "box", half: [0.1, 0.08, 0.1] }, centre: [0.2, 0.45, 0.3], temperature: 233 },
      { stuff: wood, shape: { kind: "box", half: [0.14, 0.05, 0.08] }, centre: [0.52, 0.45, 0.3] },
      { stuff: granite, shape: { kind: "box", half: [0.08, 0.08, 0.08] }, centre: [0.84, 0.45, 0.3] },
    ],
    pools: [{ centre: [0.51, 0.153, 0.306], half: [0.51, 0.153, 0.306], temperature: 275 }],
  },
  // Down is wherever the mass is. Around it: a ring of balls on circular orbits, v = sqrt(GM / r), and matter at rest that falls.
  space: {
    kind: "stiff", title: "Космос", planets: [{ centre: [1, 0.8, 0.8], pull: 0.12 }], heatPace: 1, vessel: [2, 1.6, 1.6], space: true,
    hint: "Ни пола, ни воздуха: одна масса в центре. Песок и камни падают к ней со всех сторон, шарики летят по орбитам. Масса взята огромной, чтобы не ждать часами.",
    bodies: [
      { stuff: granite, shape: { kind: "ball", radius: 0.2 }, centre: [1, 0.8, 0.8], fixed: true },
      ...Array.from({ length: 12 }, (_, i): StiffBody => {
        const a = (i / 12) * Math.PI * 2, r = 0.62 + 0.05 * (i % 3), v = Math.sqrt(0.12 / r);
        return { stuff: rigidSteel, shape: { kind: "ball", radius: 0.022 }, centre: [1 + r * Math.cos(a), 0.8, 0.8 + r * Math.sin(a)], velocity: [-v * Math.sin(a), 0, v * Math.cos(a)] };
      }),
      { stuff: sand, shape: { kind: "grains", half: [0.13, 0.13, 0.13], radius: 0.011 }, centre: [1, 1.32, 0.8] },
      { stuff: sand, shape: { kind: "grains", half: [0.1, 0.1, 0.1], radius: 0.011 }, centre: [1.05, 0.33, 0.75] },
      { stuff: ice, shape: { kind: "box", half: [0.06, 0.04, 0.05] }, centre: [0.62, 1.1, 0.8] },
      { stuff: granite, shape: { kind: "box", half: [0.05, 0.05, 0.05] }, centre: [1.4, 1.1, 0.9] },
      { stuff: wood, shape: { kind: "box", half: [0.09, 0.02, 0.03] }, centre: [1.3, 0.45, 0.6] },
    ],
    pools: [],
  },
  // Charpy's test: the same bars, supports and blows, only temperature differs.
  temper: {
    kind: "stiff", title: "Одна сталь", ...ground, vessel: [2, 1, 1.2],
    hint: "Одно и то же железо, шар 33 кг, 8 м/с. Слева −196°: лопается. Посередине 20°: гнётся. Справа 1200°: складывается. Прочность настоящая.",
    bodies: [77, 293, 1473].flatMap((temperature, i): StiffBody[] => {
      const x = 0.4 + i * 0.6;
      return [
        { stuff: rigidSteel, shape: { kind: "box", half: [0.1, 0.17, 0.06] }, centre: [x, 0.17, 0.2], fixed: true },
        { stuff: rigidSteel, shape: { kind: "box", half: [0.1, 0.17, 0.06] }, centre: [x, 0.17, 1], fixed: true },
        { stuff: iron, shape: { kind: "rod", half: [0.035, 0.02, 0.47] }, centre: [x, 0.3605, 0.6], temperature },
        { stuff: rigidSteel, shape: { kind: "ball", radius: 0.1 }, centre: [x, 0.8, 0.6], velocity: [0, -7.5, 0] },
      ];
    }),
    pools: [],
  },
  rope: {
    kind: "rope", title: "Верёвка", ...ground, vessel: [2, 1.4, 1],
    hint: "Тяните концы. Форма покоя находится сразу, из одного уравнения, без ожидания, пока верёвка докачается.",
    from: [0.25, 0.95, 0.5], to: [1.75, 1.15, 0.5], length: 1.9, line: 0.25,
    small: { centre: [1, -0.2, 0.5], pull: 20, radius: 0.55 },
  },
  rubber: {
    kind: "soft", title: "Резина", ...ground, vessel: [1.5, 1.2, 0.9], grain: 0.05,
    hint: "Резина по-настоящему мягкая, поэтому считается как упругое тело. Коснитесь её.",
    bodies: [box(rubber, [0.45, 0.3, 0.45], [0.15, 0.3, 0.15]), ball(rubber, [1.05, 0.7, 0.45], 0.18)],
  },
} as const satisfies Record<string, Scene>;

export type SceneId = keyof typeof scenes;
