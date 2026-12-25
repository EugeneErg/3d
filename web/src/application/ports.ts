import type { Body, Scene } from "../domain/scene.ts";
import type { Substance } from "../domain/substance.ts";

/** Numbers per piece in `Pieces.data`. */
export const pieceSize = 5;

/** Pieces of matter: x, y, z, look = substance index + 0.25 if melted or 0.5 if broken, temperature in kelvin. */
export interface Pieces {
  readonly count: number;
  readonly data: Float32Array;
}

/** Anything that can move matter: the CPU core today, a GPU one tomorrow. */
export interface MatterEngine {
  open(scene: Scene): void;
  /** Returns false when there is no room left. */
  add(body: Body): boolean;
  /** Returns the time actually simulated, not more than asked. */
  advance(seconds: number, maxSteps: number): number;
  pieces(): Pieces;
  /** Substances in the order their indices appear in `pieces`. */
  substances(): readonly Substance[];
}

export interface Stopwatch {
  /** Milliseconds. */
  now(): number;
}
