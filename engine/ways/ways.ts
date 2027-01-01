import { ahead, atOnce } from "../device/build";
import type { Scene } from "../world/scene";
import { Law, ready } from "./cpu/law";
import { Bodies } from "./gpu/bodies/bodies";
import { BodyPipes } from "./gpu/bodies/pipes";
import { Pipes } from "./gpu/pipes";
import { ShorePipes } from "./gpu/shore/pipes";
import { Shore } from "./gpu/shore/shore";
import { Solver } from "./gpu/solver";
import type { Way } from "./way";

/** Выбирает, кто поведёт сцену. Программы собирает один раз, когда они впервые понадобились. */
export class Ways {
  private grains: Pipes | null = null; private things: BodyPipes | null = null; private shore: ShorePipes | null = null;
  constructor(private readonly gpu: GPUDevice) {}
  /** Собирает впрок то, чего первой сцене не нужно. */
  async prepare(): Promise<void> { const { gpu } = this, things = await ahead(gpu, make => new BodyPipes(gpu, make)); this.things ??= things; const shore = await ahead(gpu, make => new ShorePipes(gpu, make)); this.shore ??= shore; }
  /** Без этого не начать ни одной сцены: твёрдое собирается не сразу. */
  static ready = ready;
  begin(scene: Scene): Way {
    const { gpu } = this, { yard } = scene, grains = () => this.grains ??= new Pipes(gpu), things = () => this.things ??= new BodyPipes(gpu, atOnce(gpu));
    if (!yard) return new Solver(gpu, grains(), scene);
    // Есть куда налить – тела стоят в воде.
    if (scene.capacity) return new Shore(gpu, { grains: grains(), things: things(), shore: this.shore ??= new ShorePipes(gpu, atOnce(gpu)) }, scene, yard);
    if (yard.law) return new Law(gpu, yard, scene);
    const all = new Bodies(gpu, things(), yard, scene); for (const t of yard.things) all.add(t); return all;
  }
}
