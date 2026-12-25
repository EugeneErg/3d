import { pieceSize } from "../application/ports.ts";
import type { MatterEngine, Pieces } from "../application/ports.ts";
import type { Body, Scene } from "../domain/scene.ts";
import type { Substance } from "../domain/substance.ts";

interface Core {
  readonly memory: WebAssembly.Memory;
  initialize(): void;
  open(x: number, y: number, z: number, spacing: number): number;
  addMass(x: number, y: number, z: number, gm: number): number;
materialDraft(): number;
  materialFields(): number;
  addMaterial(): number;
  setHeatPace(pace: number): void;
  addBox(material: number, ...rest: number[]): number;
  addBall(material: number, ...rest: number[]): number;
  advance(time: number, maxSteps: number): number;
  count(): number;
  pieces(): number;
}

const never = 1e9;
/** The order of the fields of `Material` in core/include/matter/material.hpp. */
const numbers = (s: Substance): number[] => [
  s.density, s.bulk, s.shear, s.yield ?? never, s.thermalYield ?? 0, s.yieldCooling ?? 0, s.yieldHurry ?? 0,
  s.tensile ?? never, s.friction ?? 0, s.viscosity ?? 0, s.grip ?? 0,
  s.heatCapacity, s.conductivity, s.melting ?? never, s.meltingHeat ?? 0, s.boiling ?? never, s.gasConstant ?? 0,
];

/** Adapter of the C++ core compiled to WebAssembly. */
export class WasmEngine implements MatterEngine {
  private readonly core: Core;
  private readonly known = new Map<Substance, number>();

  private constructor(core: Core) {
    this.core = core;
  }

  static async create(binary: BufferSource): Promise<WasmEngine> {
    const { instance } = await WebAssembly.instantiate(binary, {});
    const core = instance.exports as unknown as Core;
    core.initialize();
    return new WasmEngine(core);
  }

  open(scene: Scene): void {
    this.known.clear();
    if (!this.core.open(...scene.vessel, scene.grain)) throw new Error(`Сцена «${scene.title}» не помещается в сетку`);
    this.core.setHeatPace(scene.heatPace);
    for (const p of scene.planets) this.core.addMass(...p.centre, p.pull);
  }

  add(body: Body): boolean {
    const material = this.materialOf(body.substance), { shape } = body;
    const start = [...body.velocity, body.temperature, Number(body.broken ?? false)];
    if (material < 0) return false;
    const id = shape.kind === "box"
      ? this.core.addBox(material, ...body.centre, ...shape.half, ...start)
      : this.core.addBall(material, ...body.centre, shape.radius, ...start);
    return id >= 0;
  }

  advance(seconds: number, maxSteps: number): number {
    return this.core.advance(seconds, maxSteps);
  }

  pieces(): Pieces {
    const count = this.core.count();
    return { count, data: new Float32Array(this.core.memory.buffer, this.core.pieces(), count * pieceSize) };
  }

  substances(): readonly Substance[] {
    return [...this.known.keys()];
  }

  private materialOf(s: Substance): number {
    let id = this.known.get(s);
    if (id === undefined) {
      const values = numbers(s);
      if (values.length !== this.core.materialFields()) throw new Error("Core and page disagree on the fields of a material");
      new Float32Array(this.core.memory.buffer, this.core.materialDraft(), values.length).set(values);
      id = this.core.addMaterial();
      if (id >= 0) this.known.set(s, id);
    }
    return id;
  }
}
