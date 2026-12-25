import type { Hands, MatterEngine } from "../application/ports.ts";
import type { StiffScene } from "../domain/scene.ts";
import type { StiffBody, Stuff, Tool } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { ice } from "../domain/stiff.ts";
import { scale } from "../domain/vector.ts";
import { nearest } from "./nearest.ts";

interface Core {
  readonly memory: WebAssembly.Memory;
  initialize(): void;
  open(x: number, y: number, z: number, waterCell: number, heatPace: number): number;
  addMass(x: number, y: number, z: number, gm: number): number;
  stuffDraft(): number;
  stuffFields(): number;
  addStuff(): number;
  addBox(stuff: number, ...rest: number[]): number;
  addBall(stuff: number, ...rest: number[]): number;
  addGrains(stuff: number, ...rest: number[]): number;
  addCrystals(stuff: number, ...rest: number[]): number;
  setJet(on: number, ...rest: number[]): void;
  setAir(temperature: number, touch: number): void;
  setDrain(on: number): void;
  setWalls(on: number): void;
  setIce(stuff: number): void;
  addSoft(stuff: number, ...rest: number[]): number;
  isStill(): number;
  addRod(stuff: number, ...rest: number[]): number;
  addHeap(stuff: number, ...rest: number[]): number;
  setMostWater(litres: number): void;
  massOf(phase: number): number;
  fillWater(...rest: number[]): void;
  advance(time: number, maxSteps: number): number;
  corners(): number;
  drawCorners(): number;
  balls(): number;
  drawBalls(): number;
  drops(): number;
  dropFields(): number;
  dropCount(): number;
  bodyCount(): number;
  film(): number;
  filmSide(axis: number): number;
  filmed(): number;
  looseDrops(): number;
  looseCount(): number;
}

/** What there is to draw. Numbers per item: corner 11, ball 9, drop `dropSize`. */
export interface Shapes {
  /** Triangles: position, normal, place in the uncut body, look = stuff + 0.5 on a fresh break, temperature. */
  readonly corners: Float32Array;
  /** Position, radius, turn (w, x, y, z), stuff. */
  readonly balls: Float32Array;
  readonly drops: Float32Array;
  readonly dropSize: number;
  readonly film?: Film;
}
/** The surface of water: how full each eighth of a cell is, 0..255, one half being the surface. */
export interface Film {
  readonly sides: Vector;
  readonly full: Uint8Array;
  /** Changes only when the water does. */
  readonly number: number;
  /** Lone drops too small for the field: positions. */
  readonly loose: Float32Array;
}
export const cornerSize = 11, ballSize = 9;

const never = 1e30;
/** The order of the fields of `Stuff` in core/include/stiff/body.hpp. */
const numbers = (s: Stuff): number[] => [
  s.density, s.young, s.tensile ?? never, s.friction, s.rolling ?? 0, s.bounce, s.heatCapacity, s.melting ?? 1e9, s.meltingHeat ?? 0,
  s.yield?.cold ?? never, s.yield?.thermal ?? 0, s.yield?.cooling ?? 0, s.yield?.hurry ?? 0, s.conductivity, s.poisson ?? 0,
];

/** Adapter of the core for matter that keeps its shape, and for water. */
export class StiffEngine implements MatterEngine<StiffScene, StiffBody>, Hands<Tool> {
  private readonly core: Core;
  private readonly known = new Map<Stuff, number>();
  private vessel: Vector = [1, 1, 1];
  private target: Vector = [0, 0, 0];
  private tool: Tool | null = null;
  private watery = false;

  private constructor(core: Core) {
    this.core = core;
  }
  static async create(binary: BufferSource): Promise<StiffEngine> {
    const { instance } = await WebAssembly.instantiate(binary, {});
    const core = instance.exports as unknown as Core;
    core.initialize();
    return new StiffEngine(core);
  }

  open(scene: StiffScene): void {
    this.known.clear();
    this.vessel = scene.vessel;
    this.target = scale(scene.vessel, 0.5);
    if (!this.core.open(...scene.vessel, scene.waterCell ?? 0, scene.heatPace)) throw new Error(`Сцена «${scene.title}» не помещается в сетку`);
    this.core.setWalls(Number(!scene.space));
    this.core.setDrain(Number(scene.drain ?? false));
    this.watery = scene.waterCell !== undefined;
    if (this.watery) this.core.setIce(this.idOf(ice));
    if (scene.mostWater) this.core.setMostWater(scene.mostWater);
    this.use(null);
    for (const p of scene.planets) this.core.addMass(...p.centre, p.pull);
    for (const p of scene.pools) this.core.fillWater(...p.centre, ...p.half, p.temperature);
  }

  add(body: StiffBody): boolean {
    const { shape, centre } = body, stuff = this.idOf(body.stuff), velocity = body.velocity ?? [0, 0, 0], temperature = body.temperature ?? 293;
    switch (shape.kind) {
      case "box": return this.core.addBox(stuff, ...centre, ...shape.half, ...velocity, temperature, Number(body.fixed ?? false)) >= 0;
      case "crystals": return this.core.addCrystals(stuff, ...centre, ...shape.half, shape.grain, temperature, Number(body.fixed ?? false)) >= 0;
      case "ball": return this.core.addBall(stuff, ...centre, shape.radius, ...velocity, temperature, Number(body.fixed ?? false)) >= 0;
      case "softBox": return this.core.addSoft(stuff, ...centre, ...shape.half, shape.spacing, ...velocity) >= 0;
      case "softBall": return this.core.addSoft(stuff, ...centre, shape.radius, 0, 0, shape.spacing, ...velocity) >= 0;
      case "rod": return this.core.addRod(stuff, ...centre, ...shape.half, ...velocity, temperature) >= 0;
      case "heap": return this.core.addHeap(stuff, ...centre, shape.slope, shape.radius) > 0;
      case "grains": return this.core.addGrains(stuff, ...centre, ...shape.half, shape.radius) > 0;
    }
  }

  use(tool: Tool | null): void {
    this.tool = tool;
    this.core.setAir(tool?.air?.temperature ?? 293, tool?.air?.touch ?? 10);
    this.point();
  }
  aim(at: Vector): void {
    this.target = at;
    this.point();
  }
  /** The nozzle hangs above the touched place. */
  private point(): void {
    const jet = this.tool?.jet, [x, , z] = this.target;
    this.core.setJet(Number(!!jet), x, this.vessel[1] - 0.06, z, 0, -(jet?.speed ?? 1), 0, jet?.radius ?? 0.02, jet?.temperature ?? 290);
  }

  advance(seconds: number, maxSteps: number): number {
    return this.core.advance(seconds, maxSteps);
  }

  count(): number {
    return this.core.bodyCount() + this.core.dropCount();
  }

  /** Where the water is: in ice, in the vessel, in the air. */
  note(): string | null {
    if (!this.watery) return null;
    const [solid, liquid, steam] = [0, 1, 2].map((p) => this.core.massOf(p).toFixed(1).replace(".", ",")) as [string, string, string];
    const air = Math.round((this.tool?.air?.temperature ?? 293) - 273);
    return `воздух ${air}° · лёд ${solid} кг · вода ${liquid} л${steam === "0,0" ? "" : ` · пар ${steam} кг`}`;
  }

  pick(from: Vector, ray: Vector): Vector | null {
    const { corners, balls } = this.shapes(), a = nearest(from, ray, balls.length / ballSize, balls, ballSize, (i) => balls[i * ballSize + 3]!);
    const far = (p: Vector) => Math.hypot(p[0] - from[0], p[1] - from[1], p[2] - from[2]);
    let best = a ? far(a) : Infinity;
    for (let i = 0; i < corners.length; i += cornerSize * 3) {
      const t = meets(from, ray, corners, i);
      if (t < best) best = t;
    }
    return best < Infinity ? [from[0] + ray[0] * best, from[1] + ray[1] * best, from[2] + ray[2] * best] : null;
  }

  shapes(): Shapes {
    const { core } = this, view = (at: number, length: number) => new Float32Array(core.memory.buffer, at, length), dropSize = core.dropFields();
    return {
      corners: view(core.corners(), core.drawCorners() * cornerSize),
      balls: view(core.balls(), core.drawBalls() * ballSize),
      drops: view(core.drops(), core.dropCount() * dropSize),
      dropSize,
      ...(this.watery ? { film: this.film() } : {}),
    };
  }
  private film(): Film {
    const { core } = this, at = core.film(), sides: Vector = [core.filmSide(0), core.filmSide(1), core.filmSide(2)];
    return {
      sides, number: core.filmed(), full: new Uint8Array(core.memory.buffer, at, sides[0] * sides[1] * sides[2]),
      loose: new Float32Array(core.memory.buffer, core.looseDrops(), core.looseCount() * 3),
    };
  }
  /** Water and rubber have stopped for good. */
  still(): boolean {
    return this.core.isStill() !== 0;
  }
  stuffs(): readonly Stuff[] {
    return [...this.known.keys()];
  }

  private idOf(s: Stuff): number {
    let id = this.known.get(s);
    if (id === undefined) {
      const values = numbers(s);
      if (values.length !== this.core.stuffFields()) throw new Error("Core and page disagree on the fields of a substance");
      new Float32Array(this.core.memory.buffer, this.core.stuffDraft(), values.length).set(values);
      id = this.core.addStuff();
      this.known.set(s, id);
    }
    return id;
  }
}

/** Distance along the ray to a triangle that starts at `i`, or infinity (Moeller and Trumbore). */
function meets(from: Vector, ray: Vector, c: Float32Array, i: number): number {
  const at = (k: number, a: number) => c[i + k * cornerSize + a]!;
  const e = [0, 1, 2].map((a) => at(1, a) - at(0, a)), f = [0, 1, 2].map((a) => at(2, a) - at(0, a)), s = [0, 1, 2].map((a) => from[a]! - at(0, a));
  const px = ray[1] * f[2]! - ray[2] * f[1]!, py = ray[2] * f[0]! - ray[0] * f[2]!, pz = ray[0] * f[1]! - ray[1] * f[0]!, d = e[0]! * px + e[1]! * py + e[2]! * pz;
  if (Math.abs(d) < 1e-12) return Infinity;
  const u = (s[0]! * px + s[1]! * py + s[2]! * pz) / d;
  const qx = s[1]! * e[2]! - s[2]! * e[1]!, qy = s[2]! * e[0]! - s[0]! * e[2]!, qz = s[0]! * e[1]! - s[1]! * e[0]!;
  const v = (ray[0] * qx + ray[1] * qy + ray[2] * qz) / d, t = (f[0]! * qx + f[1]! * qy + f[2]! * qz) / d;
  return u >= 0 && v >= 0 && u + v <= 1 && t > 0 ? t : Infinity;
}
