import type { Substance } from "./substance.ts";
import { ice, metal, rubber, sand, stone } from "./substance.ts";
import type { Vector } from "./vector.ts";

export type Shape =
  | { readonly kind: "box"; readonly half: Vector }
  | { readonly kind: "ball"; readonly radius: number };

export interface Body {
  readonly substance: Substance;
  readonly shape: Shape;
  readonly centre: Vector;
  readonly velocity: Vector;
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
  readonly bodies: readonly Body[];
}

const rest: Vector = [0, 0, 0];
const box = (substance: Substance, centre: Vector, half: Vector, velocity = rest): Body =>
  ({ substance, shape: { kind: "box", half }, centre, velocity });
export const ball = (substance: Substance, centre: Vector, radius: number, velocity = rest): Body =>
  ({ substance, shape: { kind: "ball", radius }, centre, velocity });

const earth: Planet = { centre: [0, -6.371e6, 0], pull: 9.81 * 6.371e6 ** 2 };
const vessel: Vector = [2, 1.4, 1];

export const scenes = {
  row: {
    title: "Четыре вещества",
    hint: "Камень, лёд, металл и резина одинаковой формы. Коснитесь бруска: в него полетит стальной шар.",
    vessel, grain: 0.05, planets: [earth],
    bodies: [stone, ice, metal, rubber].map((s, i) => box(s, [0.3 + i * 0.47, 0.3, 0.5], [0.1, 0.3, 0.125])),
  },
  bridge: {
    title: "Мост",
    hint: "Каменная плита на двух стальных опорах. Коснитесь её середины: полетит шар.",
    vessel, grain: 0.05, planets: [earth],
    bodies: [
      box(metal, [0.4, 0.25, 0.5], [0.15, 0.25, 0.15]), box(metal, [1.6, 0.25, 0.5], [0.15, 0.25, 0.15]),
      box(stone, [1, 0.6, 0.5], [0.8, 0.1, 0.125]),
    ],
  },
  sand: {
    title: "Песок",
    hint: "Песок держит склон, пока трение сильнее веса. Бросьте в него шар.",
    vessel, grain: 0.05, planets: [earth],
    bodies: [box(sand, [0.3, 0.3, 0.5], [0.3, 0.3, 0.3])],
  },
} as const satisfies Record<string, Scene>;

export type SceneId = keyof typeof scenes;
