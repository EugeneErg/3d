import { ahead, atOnce } from "../device/build";
import type { Scene } from "../world/scene";
import { Lab } from "./cpu/lab";
import { Law, ready } from "./cpu/law";
import { Pipes } from "./gpu/pipes";
import { ShorePipes } from "./gpu/shore/pipes";
import { Shore } from "./gpu/shore/shore";
import { Solver } from "./gpu/solver";
import type { Way } from "./way";

/** Выбирает, кто поведёт сцену. Программы собирает один раз, когда они впервые понадобились. */
export class Ways {
  private grains: Pipes | null = null; private shore: ShorePipes | null = null;
  constructor(private readonly gpu: GPUDevice) {}
  /** Собирает впрок то, чего первой сцене не нужно. */
  async prepare(): Promise<void> { const { gpu } = this, shore = await ahead(gpu, make => new ShorePipes(gpu, make)); this.shore ??= shore; }
  /** Без этого не начать ни одной сцены: твёрдое собирается не сразу. */
  static ready = ready;
  begin(scene: Scene): Way {
    const { gpu } = this, { yard } = scene, grains = () => this.grains ??= new Pipes(gpu);
    if (scene.lab) return new Lab(gpu, scene.lab, scene);
    if (!yard) return new Solver(gpu, grains(), scene);
    // Есть куда налить – тела стоят в воде.
    if (scene.capacity) return new Shore(gpu, { grains: grains(), shore: this.shore ??= new ShorePipes(gpu, atOnce(gpu)) }, scene, yard);
    return new Law(gpu, yard, scene);
  }
}
