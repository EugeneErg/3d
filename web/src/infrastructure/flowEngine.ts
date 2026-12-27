import type { Hands, MatterEngine } from "../application/ports.ts";
import type { FlowScene, Substance } from "../domain/flow.ts";
import { airTension, bubble, substanceOf, water } from "../domain/flow.ts";
import type { StiffBody, Stuff, Tool } from "../domain/stiff.ts";
import { ice } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { ballSize, cornerSize, meets, type Shapes } from "./stiffEngine.ts";

interface Core {
  readonly memory: WebAssembly.Memory;
  initialize(): void;
  substance(): number;
  know(clear: number): number;
  kin(what: number, with_: number): void;
  open(x: number, y: number, z: number, cell: number, pace: number): number;
  setAir(tension: number, wets: number, room: number, touch: number): void;
  setPlate(x0: number, z0: number, x1: number, z1: number, warmth: number, on: number): void;
  setGas(on: number, humid: number, damp: number): void;
  torch(on: number, x: number, y: number, z: number, dx: number, dy: number, dz: number): void;
  drawBubbles(): number;
  bubbles(): number;
  drawGas(x: number, y: number, z: number, lamp: number): number;
  gasPicture(): number;
  gasCells(axis: number): number;
  fireLight(): number;
  vapour(): number;
  setGravity(x: number, y: number, z: number): void;
  fill(x0: number, y0: number, z0: number, x1: number, y1: number, z1: number, what: number, warmth: number): void;
  body(kind: number, x: number, y: number, z: number, a: number, b: number, c: number, what: number, warmth: number, vx: number, vy: number, vz: number, fixed: number, watts: number, upTo: number): number;
  spout(on: number, what: number, warmth: number, radius: number, speed: number): void;
  aim(x: number, y: number, z: number): void;
  bathe(what: number, warmth: number): void;
  advance(time: number, most: number): number;
  count(): number;
  solidShare(what: number): number;
  warmth(what: number): number;
  drawMatter(): number;
  corners(): number;
  drawClear(): number;
  clears(): number;
}

const nothing: readonly never[] = [];

/** Adapter of the new core of liquids (core/include/flow). */
export class FlowEngine implements MatterEngine<FlowScene, StiffBody>, Hands<Tool> {
  private readonly core: Core;
  private known: Substance[] = [];
  private drawn = 0;
  private cell = 0.01;
  private burner = false;
  private last: Vector = [0, 0, 0];
  private vessel: Vector = [1, 1, 1];
  private jet: Tool["jet"] | null = null;
  private picture: Shapes | null = null;

  private constructor(core: Core) { this.core = core; }
  static async create(binary: BufferSource): Promise<FlowEngine> {
    const { instance } = await WebAssembly.instantiate(binary, {}), core = instance.exports as unknown as Core;
    core.initialize();
    return new FlowEngine(core);
  }

  open(scene: FlowScene): void {
    const { core } = this;
    this.known = []; this.jet = null; this.burner = false; this.picture = null; this.vessel = scene.vessel; this.last = [scene.vessel[0] / 4, scene.vessel[1] / 4, scene.vessel[2] / 2];
    if (!core.open(...scene.vessel, scene.cell, scene.heatPace)) throw new Error(`Сцена «${scene.title}» не помещается в сетку`);
    const [width, height, depth] = scene.vessel, middle: Vector = [width / 2, height / 2, depth / 2], pull = [0, 0, 0];
    for (const { centre, pull: strength } of scene.planets) {
      const d = middle.map((x, a) => centre[a]! - x), far = Math.hypot(...d);
      d.forEach((x, a) => { pull[a]! += strength * x / far ** 3; });
    }
    core.setGravity(pull[0]!, pull[1]!, pull[2]!);
    for (const f of scene.fills ?? []) core.fill(...f.from, ...f.to, this.idOf(f.what), f.temperature);
    for (const { stuff, centre: c, half: h, temperature } of scene.pools ?? []) core.fill(c[0] - h[0], c[1] - h[1], c[2] - h[2], c[0] + h[0], c[1] + h[1], c[2] + h[2], this.idOf(substanceOf(stuff ?? ice)), temperature);
    core.setAir(airTension, this.idOf(water), 293, 10);  // clean glass is wetted by water
    core.setGas(1, this.idOf(water), 0.5);
    this.cell = scene.cell;
    const p = scene.plate;
    if (p) core.setPlate(...p.from, ...p.to, p.temperature, 1);
  }
  add(b: StiffBody): boolean {
    const { shape } = b, [x, y, z] = b.centre, [vx, vy, vz] = b.velocity ?? [0, 0, 0], round = shape.kind === "ball" || shape.kind === "softBall";
    if (shape.kind === "heap") return false;
    const [p, q, r] = "half" in shape ? shape.half : [shape.radius, shape.radius, shape.radius];
    return this.core.body(Number(round), x, y, z, p, q, r, this.idOf(substanceOf(b.stuff)), b.temperature ?? 293, vx, vy, vz, Number(b.fixed ?? false), b.heater?.watts ?? 0, b.heater?.upTo ?? 0) !== 0;
  }
  use(tool: Tool | null): void {
    if (tool?.bath !== undefined) { this.known.forEach((s, k) => { if (s.clear) this.core.bathe(k, tool.bath!); }); return; }
    if (tool?.freeze !== undefined) { this.known.forEach((s, k) => { if (s.clear) this.core.bathe(k, 273.15 + tool.freeze!); }); return; }
    this.jet = tool?.jet ?? null;
    this.burner = tool?.torch ?? false;
    this.core.torch(0, 0, 0, 0, 0, -1, 0);
    this.core.spout(0, 0, 293, 0.01, 1);
    if (this.jet) this.aim(this.last);  // it runs at once, there where one touched last
  }
  /** The nozzle hangs a quarter of a metre over the touched place, or as high as the vessel lets it. */
  aim(at: Vector, along: Vector = [0, -1, 0]): void {
    this.last = at;
    if (this.burner) this.core.torch(1, ...at, ...along);
    const j = this.jet;
    if (!j) return;
    const within = (v: number, a: number) => Math.min(this.vessel[a]! - j.radius, Math.max(j.radius, v));
    this.core.aim(within(at[0], 0), Math.min(this.vessel[1] - 0.02, at[1] + 0.25), within(at[2], 2));
    this.core.spout(1, this.idOf(substanceOf(j.stuff ?? ice)), j.temperature, j.radius, j.speed);
  }
  advance(seconds: number, maxSteps: number): number { return this.core.advance(seconds, maxSteps); }
  count(): number { return this.core.count(); }
  note(): string {
    const { core } = this;
    const parts = this.known.map((s, k) => {
      const t = core.warmth(k), solid = core.solidShare(k), name = s === water ? (solid > 0.5 ? "лёд" : "вода") : s.look.name.toLowerCase();
      return t > 0 ? `${name} ${Math.round(t - 273.15)}°${solid > 0.004 && solid < 0.996 ? `, твёрдого ${Math.round(solid * 100)} %` : ""}` : "";
    });
    const steam = core.vapour() * 1000;
    if (steam > 1) parts.push(`пар ${steam.toFixed(1).replace(".", ",")} г`);
    return "новое ядро · " + parts.filter(Boolean).join(" · ");
  }
  pick(from: Vector, ray: Vector): Vector | null {
    const seen = this.picture ?? this.shapes(), skin = seen.water!.corners;
    let best = Infinity;
    for (let i = 0; i < seen.corners.length; i += cornerSize * 3) best = Math.min(best, meets(from, ray, seen.corners, i));
    for (let i = 0; i < skin.length; i += 18) best = Math.min(best, meets(from, ray, skin, i, 6));
    if (best === Infinity && ray[1] < 0) {
      const t = -from[1] / ray[1], x = from[0] + ray[0] * t, z = from[2] + ray[2] * t;
      if (x > 0 && z > 0 && x < this.vessel[0] && z < this.vessel[2]) best = t;
    }
    return best < Infinity ? [from[0] + ray[0] * best, from[1] + ray[1] * best, from[2] + ray[2] * best] : null;
  }

  shapes(): Shapes {
    const { core } = this, corners = core.drawMatter(), clear = core.drawClear();
    return this.picture = {
      corners: new Float32Array(core.memory.buffer, core.corners(), corners * cornerSize),
      balls: this.bubbles(), drops: new Float32Array(), dropSize: ballSize,
      water: { corners: new Float32Array(core.memory.buffer, core.clears(), clear * 6), number: ++this.drawn, loose: new Float32Array() },
      air: (light, lamp) => {
        const number = core.drawGas(...light, Number(lamp)), size = [core.gasCells(0), core.gasCells(1), core.gasCells(2)] as const;
        return number ? { cells: new Uint8Array(core.memory.buffer, core.gasPicture(), size[0] * size[1] * size[2] * 4), size, cell: this.cell, number } : null;
      },
      fire: this.light(),
    };
  }
  /** Where the fire is and how brightly it is seen: the eye gets used to a strong light. */
  private light(): [number, number, number, number] {
    const [x, y, z, watts] = new Float32Array(this.core.memory.buffer, this.core.fireLight(), 4) as unknown as [number, number, number, number];
    return [x, y, z, watts / (1 + watts / 3000)];
  }
  stuffs(): readonly Stuff[] { return this.known.length ? [...this.known.map((s) => s.look), bubble] : nothing; }
  /** The greatest of the bubbles that are finer than a cell, as balls: place, radius, turn, stuff, warmth. */
  private bubbles(): Float32Array {
    const { core } = this, n = core.drawBubbles(), from = new Float32Array(core.memory.buffer, core.bubbles(), n * 4), step = Math.max(1, Math.ceil(n / 2500)), out: number[] = [];
    for (let i = 0; i < n; i += step) if (from[i * 4 + 3]! > 0.0015) out.push(from[i * 4]!, from[i * 4 + 1]!, from[i * 4 + 2]!, from[i * 4 + 3]!, 1, 0, 0, 0, this.known.length, 293);
    return Float32Array.from(out);
  }

  private idOf(s: Substance): number {
    const had = this.known.indexOf(s);
    if (had >= 0) return had;
    const b = s.breaks, g = s.glows, into = b ?? g, next = into ? this.idOf(into.into) : -1, gas = b ? this.idOf(b.gas) : -1;
    new Float32Array(this.core.memory.buffer, this.core.substance(), 30).set([s.liquid, s.solid, s.swells, s.viscosity, s.tension, s.heatLiquid, s.heatSolid, s.leads, s.sets, s.melts, s.latent, s.friction, s.bounce, s.boils, s.steams, s.molar, s.burns, s.fires, s.soots, s.gives, next, gas, b?.left ?? 0, b?.often ?? 0, b?.needs ?? 0, b?.takes ?? 0, g?.heat ?? 0, g?.bites ?? 0, g?.stirs ?? 0, g?.dust ?? 0]);
    this.known.push(s);
    const id = this.core.know(Number(s.clear ?? false));
    for (let of: Substance | undefined = into?.into; of; of = (of.breaks ?? of.glows)?.into) this.core.kin(this.known.indexOf(of), id);
    return id;
  }
}
