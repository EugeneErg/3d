import { ahead, atOnce } from "../device/build";
import type { Scene } from "../world/scene";
import { Bodies } from "./gpu/bodies/bodies";
import { BodyPipes } from "./gpu/bodies/pipes";
import { Pipes } from "./gpu/pipes";
import { Solver } from "./gpu/solver";
import type { Way } from "./way";

/** Выбирает, кто поведёт сцену. Программы собирает один раз, когда они впервые понадобились. */
export class Ways {
  private grains: Pipes | null = null; private things: BodyPipes | null = null;
  constructor(private readonly gpu: GPUDevice) {}
  /** Собирает впрок то, чего первой сцене не нужно. */
  async prepare(): Promise<void> { const { gpu } = this, ready = await ahead(gpu, make => new BodyPipes(gpu, make)); this.things ??= ready; }
  begin(scene: Scene): Way {
    const { gpu } = this, { yard } = scene; if (!yard) return new Solver(gpu, this.grains ??= new Pipes(gpu), scene);
    const all = new Bodies(gpu, this.things ??= new BodyPipes(gpu, atOnce(gpu)), yard, scene); for (const t of yard.things) all.add(t); return all;
  }
}
