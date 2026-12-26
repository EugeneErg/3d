import type { Hands, MatterEngine } from "../application/ports.ts";
import type { StiffScene } from "../domain/scene.ts";
import type { StiffBody, Stuff, Tool } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { ice } from "../domain/stiff.ts";
import { add, scale } from "../domain/vector.ts";
import { nearest } from "./nearest.ts";

interface Core {
  readonly memory: WebAssembly.Memory;
  initialize(): void;
  setWhole(on: number): void;
  open(x: number, y: number, z: number, waterCell: number, heatPace: number): number;
  addMass(x: number, y: number, z: number, gm: number): number;
  stuffDraft(): number;
  stuffFields(): number;
  addStuff(): number;
  addBox(stuff: number, ...rest: number[]): number;
  addBall(stuff: number, ...rest: number[]): number;
  addGrains(stuff: number, ...rest: number[]): number;
  addIce(stuff: number, ...rest: number[]): number;
  addIceBall(stuff: number, ...rest: number[]): number;
  bathe(temperature: number): void;
  freezeAll(degrees: number): void;
  setJet(on: number, ...rest: number[]): void;
  setAir(temperature: number, touch: number): void;
  setWind(on: number, ...rest: number[]): void;
  setDrain(on: number): void;
  setWalls(on: number): void;
  setIce(stuff: number): void;
  addSoft(stuff: number, ...rest: number[]): number;
  isStill(): number;
  drawDune(): number;
  warmCells(): number;
  warmBoxes(): number;
  drawWarmth(): number;
  solids(): number;
  drawSolids(): number;
  duneCorners(): number;
  setAttraction(g: number): void;
  drawMantles(): number;
  mantleCorners(): number;
  mantleTotal(): number;
  mantleBlocks(): number;
  mantlePicture(): number;
  dunePicture(): number;
  duneStuff(): number;
  addRod(stuff: number, ...rest: number[]): number;
  addSheet(stuff: number, ...rest: number[]): number;
  addHeap(stuff: number, ...rest: number[]): number;
  setMostWater(litres: number): void;
  massOf(phase: number): number;
  fillWater(...rest: number[]): void;
  setHeater(body: number, watts: number, upTo: number): void;
  fillLiquid(stuff: number, ...rest: number[]): void;
  advance(time: number, maxSteps: number): number;
  corners(): number;
  drawCorners(): number;
  balls(): number;
  drawBalls(): number;
  drops(): number;
  dropFields(): number;
  dropCount(): number;
  bodyCount(): number;
  drawWater(): number;
  waterCorners(): number;
  waterPicture(): number;
  iceBlocks(): number;
  drawIce(): number;
  iceCorners(): number;
  icePicture(): number;
  looseDrops(): number;
  looseCount(): number;
  drawAir(x: number, y: number, z: number, point: number): number;
  airPicture(): number;
  airCells(axis: number): number;
  airCell(): number;
  drawFilm(): number;
  filmPicture(): number;
  filmSize(k: number): number;
  filmSide(): number;
  filmWater(): number;
  dewWater(): number;
  setTorch(on: number, x: number, y: number, z: number, dx: number, dy: number, dz: number): void;
  fireLight(): number;
}

/** What there is to draw. Numbers per item: corner 11, ball 9, drop `dropSize`. */
export interface Shapes {
  /** Triangles: position, normal, place in the uncut body, look = stuff + 0.5 on a fresh break, temperature. */
  readonly corners: Float32Array;
  /** Position, radius, turn (w, x, y, z), stuff. */
  readonly balls: Float32Array;
  readonly drops: Float32Array;
  readonly dropSize: number;
  readonly water?: Skin & { /** Lone drops too small for the surface: position and radius. */ readonly loose: Float32Array };
  readonly ice?: Skin & { readonly blocks: readonly Block[] };
  /** Pieces and balls as planes for rays, `solidSize` numbers each. */
  readonly solids?: Float32Array;
  /** Bodies of uneven warmth: a block of 8 x 8 x 8 cells for each (temperature, water on the skin), and where the block is. */
  readonly warmth?: { readonly cells: Float32Array; readonly boxes: Float32Array };
  /** What air carries, lit by the sun (a direction) or by a lamp (a place); null when there is nothing to see. */
  readonly air?: (light: Vector, point: boolean) => Gas | null;
  /** Droplets on the glass walls. */
  readonly film?: () => Film | null;
  /** The middle of all flames and the power of their glow, W. */
  readonly fire?: readonly [number, number, number, number];
  /** Loose matter at rest. */
  readonly dune?: Skin & { readonly blocks: readonly Block[] };
}
/** Droplets on the walls x = 0, x = W, z = 0, z = D side by side: two bytes for each patch: the root of the share of what glass can hold, and the substance and one, 0 for what is clear. */
export interface Film {
  readonly patches: Uint8Array;
  readonly wide: readonly [number, number, number, number];
  readonly high: number;
  readonly side: number;
  readonly number: number;
}
/** A block of cells from the corner of the vessel, four bytes each: mist, soot, warmth, light that gets there. */
export interface Gas {
  readonly cells: Uint8Array;
  readonly size: readonly [number, number, number];
  readonly cell: number;
  readonly number: number;
}
/** Triangles of a smooth surface: position and normal. `number` changes only when they do. */
export interface Skin {
  readonly corners: Float32Array;
  readonly number: number;
}
/** A lump of ice: its part of the corners, given in its own frame, and where that frame is. */
export interface Block {
  readonly first: number;
  readonly count: number;
  readonly at: Vector;
  readonly turn: readonly [w: number, x: number, y: number, z: number];
  readonly stuff: number;
}
export const cornerSize = 11, ballSize = 10;
/** 48 fours: see drawSolids in the core. */
export const solidSize = 192;

const never = 1e30;
/** The order of the fields of `Stuff` in core/include/stiff/body.hpp. */
const numbers = (s: Stuff): number[] => [
  s.density, s.young, s.tensile ?? never, s.friction, s.rolling ?? 0, s.bounce, s.heatCapacity, s.melting ?? 1e9, s.meltingHeat ?? 0,
  s.yield?.cold ?? never, s.yield?.thermal ?? 0, s.yield?.cooling ?? 0, s.yield?.hurry ?? 0, s.conductivity, s.poisson ?? 0, s.toughness ?? never, s.hardness ?? never, s.stretch ?? 0.5,
  s.burns?.heat ?? 0, s.burns?.from ?? 600, s.burns?.coal ?? 0.22, s.soaks ?? 0,
  s.liquid?.density ?? 0, s.liquid?.heat ?? 1000, s.liquid?.boils ?? 1e9, s.liquid?.steams ?? 1e9, s.liquid?.swells ?? 0, s.liquid?.runs ?? 1e-6, s.liquid?.pulls ?? 0, s.liquid?.molar ?? 0, Number(s.liquid?.clear ?? false),
  s.liquid?.burns?.heat ?? 0, s.liquid?.burns?.from ?? 650, s.liquid?.burns?.soot ?? 0,
];

/** Adapter of the core for matter that keeps its shape, and for water. */
export class StiffEngine implements MatterEngine<StiffScene, StiffBody>, Hands<Tool> {
  private readonly core: Core;
  private readonly known = new Map<Stuff, number>();
  private vessel: Vector = [1, 1, 1];
  private target: Vector = [0, 0, 0];
  private along: Vector = [0, 0, -1];
  private tool: Tool | null = null;
  private aimed = false;
  private watery = false;
  private airless = false;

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
    this.airless = scene.space ?? false;
    this.target = scale(scene.vessel, 0.5);
    if (!this.core.open(...scene.vessel, scene.waterCell ?? 0, scene.heatPace)) throw new Error(`Сцена «${scene.title}» не помещается в сетку`);
    this.core.setWalls(Number(!scene.space));
    this.core.setAttraction(scene.attraction ?? 0);
    this.core.setDrain(Number(scene.drain ?? false));
    this.watery = scene.waterCell !== undefined;
    this.core.setWhole(Number(!!scene.whole));
    if (this.watery) this.core.setIce(this.idOf(ice));
    if (scene.mostWater) this.core.setMostWater(scene.mostWater);
    this.use(null);
    for (const p of scene.planets) this.core.addMass(...p.centre, p.pull);
    for (const p of scene.pools) if (p.stuff) this.core.fillLiquid(this.idOf(p.stuff), ...p.centre, ...p.half, p.temperature); else this.core.fillWater(...p.centre, ...p.half, p.temperature);
  }

  add(body: StiffBody): boolean {
    const { shape, centre } = body, stuff = this.idOf(body.stuff), velocity = body.velocity ?? [0, 0, 0], temperature = body.temperature ?? 293;
    switch (shape.kind) {
      case "box":
        if (body.stuff.thaws) return this.core.addIce(stuff, ...centre, ...shape.half, Math.min(0, temperature - (body.stuff.melting ?? temperature)), Number(body.fixed ?? false)) >= 0;
        const made = this.core.addBox(stuff, ...centre, ...shape.half, ...velocity, temperature, Number(body.fixed ?? false));
        if (made >= 0 && body.heater) this.core.setHeater(made, body.heater.watts, body.heater.upTo);
        return made >= 0;
      case "ball":
        if (body.stuff.thaws) return this.core.addIceBall(stuff, ...centre, shape.radius, ...velocity, Math.min(0, temperature - (body.stuff.melting ?? temperature))) >= 0;
        return this.core.addBall(stuff, ...centre, shape.radius, ...velocity, temperature, Number(body.fixed ?? false)) >= 0;
      case "softBox": return this.core.addSoft(stuff, ...centre, ...shape.half, shape.spacing, ...velocity) >= 0;
      case "softBall": return this.core.addSoft(stuff, ...centre, shape.radius, 0, 0, shape.spacing, ...velocity) >= 0;
      case "rod": return this.core.addRod(stuff, ...centre, ...shape.half, ...velocity, temperature) >= 0;
      case "sheet": return this.core.addSheet(stuff, ...centre, ...shape.half, temperature, Number(body.fixed ?? false)) >= 0;
      case "heap": return this.core.addHeap(stuff, ...centre) > 0;
      case "grains": return this.core.addGrains(stuff, ...centre, ...shape.half, shape.radius, shape.apart ?? 1, ...velocity) > 0;
    }
  }

  use(tool: Tool | null): void {
    if (tool?.freeze !== undefined) { this.core.freezeAll(tool.freeze); return; }
    if (tool?.bath !== undefined) { this.core.bathe(tool.bath); return; }
    this.tool = tool;
    this.aimed = false;
    this.core.setAir(tool?.air?.temperature ?? 293, tool?.air?.touch ?? (this.airless ? 0 : 10));
    this.point();
  }
  aim(at: Vector, along: Vector): void {
    this.target = at;
    this.along = along;
    this.aimed = true;
    this.point();
  }
  /** The nozzle hangs above the touched place. */
  private point(): void {
    const jet = this.tool?.jet, [x, , z] = this.target;
    this.core.setJet(Number(!!jet), x, this.vessel[1] - 0.06, z, 0, -(jet?.speed ?? 1), 0, jet?.radius ?? 0.02, jet?.temperature ?? 290, jet?.stuff ? this.idOf(jet.stuff) : -1);
    this.core.setTorch(Number(!!this.tool?.torch && this.aimed), ...this.target, ...this.along);
    const wind = this.tool?.wind, from = add(this.target, scale(this.along, -0.4));
    this.core.setWind(Number(!!wind && this.aimed), ...from, ...this.along, wind?.speed ?? 0, wind?.radius ?? 0.1);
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
    const [solid, liquid, steam, soaked] = [0, 1, 2, 3].map((p) => this.core.massOf(p).toFixed(1).replace(".", ",")) as [string, string, string, string];
    const melt = this.core.massOf(-1).toFixed(1).replace(".", ","), other = melt === "0,0" ? "" : ` · других жидкостей ${melt} кг`;
    const air = Math.round((this.tool?.air?.temperature ?? 293) - 273);
    return `воздух ${air}° · лёд ${solid} кг · вода ${liquid} л${other}${soaked === "0,0" ? "" : ` · в песке ${soaked} л`}${steam === "0,0" || steam === "-0,0" || steam === "−0,0" ? "" : ` · пар ${steam} кг`}`;
  }

  pick(from: Vector, ray: Vector): Vector | null {
    const { corners, balls } = this.shapes(), a = nearest(from, ray, balls.length / ballSize, balls, ballSize, (i) => balls[i * ballSize + 3]!);
    const far = (p: Vector) => Math.hypot(p[0] - from[0], p[1] - from[1], p[2] - from[2]);
    let best = a ? far(a) : Infinity;
    for (let i = 0; i < corners.length; i += cornerSize * 3) {
      const t = meets(from, ray, corners, i);
      if (t < best) best = t;
    }
    for (const ice of [this.blocks(), this.heap()]) for (const { first, count, at, turn } of ice.blocks) {  // in the frame of the lump
      const back = (v: Vector): Vector => spin([turn[0], -turn[1], -turn[2], -turn[3]], v), o = back([from[0] - at[0], from[1] - at[1], from[2] - at[2]]), d = back(ray);
      for (let i = first; i < first + count; i += 3) {
        const t = meets(o, d, ice.corners, i * 6, 6);
        if (t < best) best = t;
      }
    }
    // The surface of water, and the floor under everything.
    if (this.watery) {
      const { corners: skin } = this.surface()!;
      for (let i = 0; i < skin.length; i += 18) { const t = meets(from, ray, skin, i, 6); if (t < best) best = t; }
    }
    if (best === Infinity && !this.airless && ray[1] < 0) {
      const t = -from[1] / ray[1], x = from[0] + ray[0] * t, z = from[2] + ray[2] * t;
      if (x > 0 && z > 0 && x < this.vessel[0] && z < this.vessel[2]) best = t;
    }
    return best < Infinity ? [from[0] + ray[0] * best, from[1] + ray[1] * best, from[2] + ray[2] * best] : null;
  }

  shapes(): Shapes {
    const { core } = this, view = (at: number, length: number) => new Float32Array(core.memory.buffer, at, length), dropSize = core.dropFields(), uneven = core.drawWarmth();
    return {
      corners: view(core.corners(), core.drawCorners() * cornerSize),
      balls: view(core.balls(), core.drawBalls() * ballSize),
      ...(uneven ? { warmth: { cells: view(core.warmCells(), uneven * 1024), boxes: view(core.warmBoxes(), uneven * 8) } } : {}),
      drops: view(core.drops(), core.dropCount() * dropSize),
      dropSize,
      ...(this.watery ? { water: this.surface() } : {}),
      ice: this.blocks(),
      dune: this.heap(),
      fire: Array.from(view(core.fireLight(), 4)) as unknown as [number, number, number, number],
      ...(this.airless ? {} : { air: (light: Vector, point: boolean) => this.air(light, point), film: () => this.film() }),
      ...(this.reflects() ? { solids: view(core.solids(), core.drawSolids() * solidSize) } : {}),
    };
  }
  private air(light: Vector, point: boolean): Gas | null {
    const { core } = this, number = core.drawAir(...light, Number(point));
    if (!number) return null;
    const size = [core.airCells(0), core.airCells(1), core.airCells(2)] as const;
    return { cells: new Uint8Array(core.memory.buffer, core.airPicture(), size[0] * size[1] * size[2] * 4), size, cell: core.airCell(), number };
  }
  private film(): Film | null {
    const { core } = this, number = core.drawFilm();
    if (!number) return null;
    const wide = [core.filmSize(0), core.filmSize(1), core.filmSize(2), core.filmSize(3)] as const, high = core.filmSize(4);
    return { patches: new Uint8Array(core.memory.buffer, core.filmPicture(), (wide[0] + wide[1] + wide[2] + wide[3]) * high * 2), wide, high, side: core.filmSide(), number };
  }
  private surface(): Shapes["water"] {
    const { core } = this, corners = core.drawWater();
    return {
      corners: new Float32Array(core.memory.buffer, core.waterCorners(), corners * 6), number: core.waterPicture(),
      loose: new Float32Array(core.memory.buffer, core.looseDrops(), core.looseCount() * 4),
    };
  }
  /** Is there a mirror for which rays have to be followed? */
  private reflects(): boolean {
    return this.stuffs().some((s) => s.look === "mirror");
  }
  private heap(): NonNullable<Shapes["dune"]> {
    const { core } = this, heaps = this.airless ? core.drawMantles() : 0;
    if (heaps) {
      const b = new Float32Array(core.memory.buffer, core.mantleBlocks(), heaps * 10);
      const blocks = Array.from({ length: heaps }, (_, i): Block => {
        const [first, corners, x, y, z, w, i_, j, k, stuff] = b.subarray(i * 10, i * 10 + 10) as unknown as number[];
        return { first: first!, count: corners!, at: [x!, y!, z!], turn: [w!, i_!, j!, k!], stuff: stuff! };
      });
      return { corners: new Float32Array(core.memory.buffer, core.mantleCorners(), core.mantleTotal() * 6), number: core.mantlePicture(), blocks };
    }
    const count = core.drawDune();
    return { corners: new Float32Array(core.memory.buffer, core.duneCorners(), count * 6), number: core.dunePicture(), blocks: count ? [{ first: 0, count, at: [0, 0, 0], turn: [1, 0, 0, 0], stuff: core.duneStuff() }] : [] };
  }
  private blocks(): NonNullable<Shapes["ice"]> {
    const { core } = this, count = core.drawIce(), b = new Float32Array(core.memory.buffer, core.iceBlocks(), count * 10);
    const blocks = Array.from({ length: count }, (_, i): Block => {
      const [first, corners, x, y, z, w, i_, j, k, stuff] = b.subarray(i * 10, i * 10 + 10) as unknown as number[];
      return { first: first!, count: corners!, at: [x!, y!, z!], turn: [w!, i_!, j!, k!], stuff: stuff! };
    });
    const end = Math.max(0, ...blocks.map((q) => q.first + q.count));
    return { blocks, number: core.icePicture(), corners: new Float32Array(core.memory.buffer, core.iceCorners(), end * 6) };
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
function meets(from: Vector, ray: Vector, c: Float32Array, i: number, size = cornerSize): number {
  const at = (k: number, a: number) => c[i + k * size + a]!;
  const e = [0, 1, 2].map((a) => at(1, a) - at(0, a)), f = [0, 1, 2].map((a) => at(2, a) - at(0, a)), s = [0, 1, 2].map((a) => from[a]! - at(0, a));
  const px = ray[1] * f[2]! - ray[2] * f[1]!, py = ray[2] * f[0]! - ray[0] * f[2]!, pz = ray[0] * f[1]! - ray[1] * f[0]!, d = e[0]! * px + e[1]! * py + e[2]! * pz;
  if (Math.abs(d) < 1e-12) return Infinity;
  const u = (s[0]! * px + s[1]! * py + s[2]! * pz) / d;
  const qx = s[1]! * e[2]! - s[2]! * e[1]!, qy = s[2]! * e[0]! - s[0]! * e[2]!, qz = s[0]! * e[1]! - s[1]! * e[0]!;
  const v = (ray[0] * qx + ray[1] * qy + ray[2] * qz) / d, t = (f[0]! * qx + f[1]! * qy + f[2]! * qz) / d;
  return u >= 0 && v >= 0 && u + v <= 1 && t > 0 ? t : Infinity;
}

const spin = ([w, x, y, z]: readonly [number, number, number, number], v: Vector): Vector => {
  const t = [2 * (y * v[2] - z * v[1]), 2 * (z * v[0] - x * v[2]), 2 * (x * v[1] - y * v[0])] as const;
  return [v[0] + w * t[0] + y * t[2] - z * t[1], v[1] + w * t[1] + z * t[0] - x * t[2], v[2] + w * t[2] + x * t[1] - y * t[0]];
};
