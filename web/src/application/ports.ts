import type { Vector } from "../domain/vector.ts";

/** Anything that can move the matter of one scene. */
export interface MatterEngine<Scene, Body> {
  open(scene: Scene): void;
  /** Returns false when there is no room left. */
  add(body: Body): boolean;
  /** Returns the time actually simulated, not more than asked. */
  advance(seconds: number, maxSteps: number): number;
  /** Pieces of all kinds, for the counter on the screen. */
  count(): number;
  /** A line about the state of things, if there is something to say. */
  note?(): string | null;
  /** Where a ray first meets matter. */
  pick(from: Vector, ray: Vector): Vector | null;
}

/** Hands that act on matter while they are on. */
export interface Hands<Tool> {
  /** Turns a tool on, or everything off. */
  use(tool: Tool | null): void;
  /** The touched place and the way one looks at it. */
  aim(at: Vector, along: Vector): void;
}

export interface Stopwatch {
  /** Milliseconds. */
  now(): number;
}

export interface View {
  readonly position: Vector;
  readonly forward: Vector;
  readonly right: Vector;
  readonly up: Vector;
  spread(aspect: number): readonly [number, number];
}

/** A scene that can be run, touched and looked at, whatever computes and draws it. */
export interface Stage {
  readonly pace: number;
  load(): void;
  tick(elapsed: number): void;
  count(): number;
  note(): string | null;
  /** Takes hold of something under the ray that can be dragged. */
  grab?(from: Vector, ray: Vector): boolean;
  drag?(from: Vector, ray: Vector): void;
  /** Aims the jet if one is on; otherwise a ball flies along the ray. Returns false when there is no room for it. */
  strike(from: Vector, ray: Vector): boolean;
  draw(view: View): void;
  readonly tools: readonly { readonly title: string }[];
  /** Turns on the tool with this number, or none. */
  use(tool: number | null): void;
}
