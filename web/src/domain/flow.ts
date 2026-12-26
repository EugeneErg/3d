import type { AnyScene } from "./scene.ts";
import type { Stuff } from "./stiff.ts";
import { ice, wax } from "./stiff.ts";
import type { Vector } from "./vector.ts";

/** A liquid, or what melts into one, as the laws of core/include/flow know it: numbers, no names. */
export interface Substance {
  /** How it looks; water and ice are clear. */
  readonly look: Stuff;
  readonly clear?: boolean;
  /** kg/m3 when just melted and when solid; share of volume for each kelvin of the liquid. */
  readonly liquid: number;
  readonly solid: number;
  readonly swells: number;
  /** Pa s */
  readonly viscosity: number;
  /** Its part in the tension of a border, N/m: between two substances it is the sum of their parts. */
  readonly tension: number;
  /** J/(kg K) */
  readonly heatLiquid: number;
  readonly heatSolid: number;
  /** W/(m K) */
  readonly leads: number;
  /** Solid below the first temperature, liquid above the second, K; J/kg between them. */
  readonly sets: number;
  readonly melts: number;
  readonly latent: number;
}

/** 0.072 N/m between water and air, 0.030 between wax and air, 0.045 between wax and water: three sums give three parts. */
export const airTension = 0.0285;
export const water: Substance = { look: ice, clear: true, liquid: 1000, solid: 917, swells: 3.5e-4, viscosity: 6e-4, tension: 0.0435, heatLiquid: 4186, heatSolid: 2100, leads: 0.63, sets: 273.15, melts: 273.65, latent: 3.34e5 };
/** Wax of a lava lamp: made so heavy that warm it is a little lighter than water and cool a little heavier. It is a mixture and sets over several degrees. */
export const paraffin: Substance = { look: wax, liquid: 996, solid: 1060, swells: 1.1e-3, viscosity: 1e-2, tension: 0.0015, heatLiquid: 2500, heatSolid: 2200, leads: 0.25, sets: 316, melts: 322, latent: 1.9e5 };

export interface FlowScene extends AnyScene {
  readonly kind: "flow";
  readonly bodies: readonly never[];
  readonly cell: number;
  readonly fills: readonly { readonly what: Substance; readonly from: Vector; readonly to: Vector; readonly temperature: number }[];
  /** A warm plate in the floor. */
  readonly plate?: { readonly from: readonly [x: number, z: number]; readonly to: readonly [x: number, z: number]; readonly temperature: number };
  /** Glass is wetted by this one. */
  readonly wets: Substance;
  readonly tools?: readonly FlowTool[];
}
export interface FlowTool {
  readonly title: string;
  /** All clear liquid is of this temperature at once: a wish, not a law. */
  readonly bath?: number;
}
