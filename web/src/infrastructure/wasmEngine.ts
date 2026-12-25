import type { MatterEngine, Pieces } from "../application/ports.ts";
import type { Body, Scene } from "../domain/scene.ts";
import type { Substance } from "../domain/substance.ts";

interface Core {
  readonly memory: WebAssembly.Memory;
  initialize(): void;
  open(x: number, y: number, z: number, spacing: number): number;
  addMass(x: number, y: number, z: number, gm: number): number;
  addMaterial(law: number, density: number, bulk: number, shear: number, strength: number, friction: number, grip: number): number;
  addBox(material: number, ...centreHalfVelocity: number[]): number;
  addBall(material: number, ...centreRadiusVelocity: number[]): number;
  advance(time: number, maxSteps: number): number;
  count(): number;
  pieces(): number;
}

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
    for (const p of scene.planets) this.core.addMass(...p.centre, p.pull);
  }

  add(body: Body): boolean {
    const material = this.materialOf(body.substance), { shape } = body;
    if (material < 0) return false;
    const id = shape.kind === "box"
      ? this.core.addBox(material, ...body.centre, ...shape.half, ...body.velocity)
      : this.core.addBall(material, ...body.centre, shape.radius, ...body.velocity);
    return id >= 0;
  }

  advance(seconds: number, maxSteps: number): number {
    return this.core.advance(seconds, maxSteps);
  }

  pieces(): Pieces {
    const count = this.core.count();
    return { count, data: new Float32Array(this.core.memory.buffer, this.core.pieces(), count * 4) };
  }

  substances(): readonly Substance[] {
    return [...this.known.keys()];
  }

  private materialOf(s: Substance): number {
    let id = this.known.get(s);
    if (id === undefined) {
      id = this.core.addMaterial(s.law, s.density, s.bulk, s.shear, s.strength, s.friction, s.grip);
      if (id >= 0) this.known.set(s, id);
    }
    return id;
  }
}
