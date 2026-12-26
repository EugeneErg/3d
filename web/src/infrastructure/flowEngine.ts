import type { Hands, MatterEngine } from "../application/ports.ts";
import type { FlowScene, FlowTool, Substance } from "../domain/flow.ts";
import { airTension } from "../domain/flow.ts";
import type { Stuff } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { ballSize, cornerSize, type Shapes } from "./stiffEngine.ts";

interface Core {
  readonly memory: WebAssembly.Memory;
  initialize(): void;
  substance(): number;
  know(clear: number): number;
  open(x: number, y: number, z: number, cell: number, pace: number): number;
  setAir(tension: number, wets: number, room: number, touch: number): void;
  setPlate(x0: number, z0: number, x1: number, z1: number, warmth: number, on: number): void;
  setGravity(x: number, y: number, z: number): void;
  fill(x0: number, y0: number, z0: number, x1: number, y1: number, z1: number, what: number, warmth: number): void;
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
export class FlowEngine implements MatterEngine<FlowScene, never>, Hands<FlowTool> {
  private readonly core: Core;
  private known: Substance[] = [];
  private drawn = 0;

  private constructor(core: Core) { this.core = core; }
  static async create(binary: BufferSource): Promise<FlowEngine> {
    const { instance } = await WebAssembly.instantiate(binary, {}), core = instance.exports as unknown as Core;
    core.initialize();
    return new FlowEngine(core);
  }

  open(scene: FlowScene): void {
    const { core } = this;
    this.known = [];
    if (!core.open(...scene.vessel, scene.cell, scene.heatPace)) throw new Error(`Сцена «${scene.title}» не помещается в сетку`);
    const [width, height, depth] = scene.vessel, middle: Vector = [width / 2, height / 2, depth / 2], pull = [0, 0, 0];
    for (const { centre, pull: strength } of scene.planets) {
      const d = middle.map((x, a) => centre[a]! - x), far = Math.hypot(...d);
      d.forEach((x, a) => { pull[a]! += strength * x / far ** 3; });
    }
    core.setGravity(pull[0]!, pull[1]!, pull[2]!);
    for (const f of scene.fills) core.fill(...f.from, ...f.to, this.idOf(f.what), f.temperature);
    core.setAir(airTension, this.idOf(scene.wets), 293, 10);
    const p = scene.plate;
    if (p) core.setPlate(...p.from, ...p.to, p.temperature, 1);
  }
  add(): boolean { return true; }
  use(tool: FlowTool | null): void {
    if (tool?.bath !== undefined) this.known.forEach((s, k) => { if (s.clear) this.core.bathe(k, tool.bath!); });
  }
  aim(): void {}
  advance(seconds: number, maxSteps: number): number { return this.core.advance(seconds, maxSteps); }
  count(): number { return this.core.count(); }
  note(): string {
    return "новое ядро · " + this.known.map((s, k) => `${s.clear ? "вода" : s.look.name.toLowerCase()} ${Math.round(this.core.warmth(k) - 273)}°${s.clear ? "" : `, застыло ${Math.round(this.core.solidShare(k) * 100)} %`}`).join(" · ");
  }
  pick(): Vector | null { return null; }

  shapes(): Shapes {
    const { core } = this, corners = core.drawMatter(), clear = core.drawClear();
    return {
      corners: new Float32Array(core.memory.buffer, core.corners(), corners * cornerSize),
      balls: new Float32Array(), drops: new Float32Array(), dropSize: ballSize,
      water: { corners: new Float32Array(core.memory.buffer, core.clears(), clear * 6), number: ++this.drawn, loose: new Float32Array() },
    };
  }
  stuffs(): readonly Stuff[] { return this.known.length ? this.known.map((s) => s.look) : nothing; }

  private idOf(s: Substance): number {
    const had = this.known.indexOf(s);
    if (had >= 0) return had;
    new Float32Array(this.core.memory.buffer, this.core.substance(), 11).set([s.liquid, s.solid, s.swells, s.viscosity, s.tension, s.heatLiquid, s.heatSolid, s.leads, s.sets, s.melts, s.latent]);
    this.known.push(s);
    return this.core.know(Number(s.clear ?? false));
  }
}
