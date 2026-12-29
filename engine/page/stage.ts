import { Camera } from "../math/camera";
import type { Vec3 } from "../math/vector";
import type { Light } from "../matter/lights";
import { hang } from "../view/lamp";
import { Painter } from "../view/painter";
import { Pipes } from "../ways/gpu/pipes";
import { Bodies } from "../ways/gpu/bodies/bodies";
import { BodyPipes } from "../ways/gpu/bodies/pipes";
import { Solver } from "../ways/gpu/solver";
import type { Way } from "../ways/way";
import { stream, thrown, tossed } from "../world/acts";
import type { Scene, Tool } from "../world/scene";
import type { Drops } from "../world/world";

/** Сцена, что сейчас идёт: ядро, картинка, глаз и ход времени. О кнопках и пальцах не знает. */
export class Stage {
  readonly painter: Painter;
  readonly camera = new Camera([0, 0, 0], 3, 0, 0);
  scene!: Scene;
  /** Кто ведёт мир: частицы и клетки (solver) или твёрдые тела (bodies). Нужно только общее – берите way. */
  way!: Way; solver: Solver | null = null; bodies: Bodies | null = null;
  /** Во сколько раз время мира идёт быстрее настоящего. */
  pace = 1;
  /** Кто-то ведёт сцену сам: обычный ход стоит. */
  busy = false;
  /** Кого позвать, когда сцена сменилась. */
  readonly changed: (() => void)[] = [];
  /** Что делает палец; нет ничего – толкает. */
  tool: Tool | null = null;
  private flow: { jet: (frame: number, at: Vec3) => Drops; at: Vec3 } | null = null;
  private readonly pipes: Pipes; private readonly bodyPipes: BodyPipes;
  private frames = 0;
  private owed = 0;

  constructor(readonly gpu: GPUDevice, readonly canvas: HTMLCanvasElement, context: GPUCanvasContext, readonly format: GPUTextureFormat) {
    this.pipes = new Pipes(gpu); this.bodyPipes = new BodyPipes(gpu); this.painter = new Painter(gpu, context, format);
  }

  build(scene: Scene, light: Light, keepLook = false): void {
    (this.way as Way | undefined)?.free(); this.scene = scene; this.solver = null; this.bodies = null;
    if (scene.yard) { const all = this.way = this.bodies = new Bodies(this.gpu, this.bodyPipes, scene.yard.seats, scene.yard.shards, scene.yard.crumb, scene); for (const t of scene.yard.things) all.add(t); this.painter.show(scene, { things: all }); }
    else { const all = this.way = this.solver = new Solver(this.gpu, this.pipes, scene); this.painter.show(scene, { grains: all }); }
    this.shine(light);
    this.frames = 0; this.owed = 0; this.flow = null;
    if (!keepLook) { const { camera } = this; camera.look = scene.look; camera.distance = scene.distance; camera.turn = scene.turn; camera.tilt = scene.tilt; }
    for (const tell of this.changed) tell();
  }

  /** Ставит источник света на его место в сцене. */
  shine(light: Light): void { this.painter.lamp = { light, at: hang(light, this.scene) }; }

  /** Доливает то, что положено на этот кадр мира. */
  pour(): void {
    const more = this.scene.pour(this.frames++, this.scene.gravity);
    if (more) this.solver?.add(more);
    if (this.flow) this.solver?.add(this.flow.jet(this.frames, this.flow.at));
  }

  /** Палец с инструментом коснулся точки at. */
  use(at: Vec3): void {
    const { tool, scene } = this;
    if (tool?.kind === "throw") { this.solver?.add(thrown(tool, scene, this.camera.eye, at)); this.bodies?.add(tossed(tool, scene, this.camera.eye, at)); } else if (tool?.kind === "pour") this.flow = { jet: stream(tool, scene), at };
  }
  /** Палец ведёт струю; ничего – убрали. */
  lead(at: Vec3 | null): void { if (this.flow) { if (at) this.flow.at = at; else this.flow = null; } }

  /** Двигает мир на кадр экрана: медленнее – меньшим куском, быстрее – несколькими кадрами мира. Каждый отправляем отдельно: у кадров разный шаг, а паспорт мира на видеокарте один. */
  advance(): void {
    const { pace, way, gpu } = this, frame = (part?: number) => { const e = gpu.createCommandEncoder(); way.frame(e, part); gpu.queue.submit([e.finish()]); };
    if (pace >= 1) { for (let k = 0; k < pace; k++) { this.pour(); frame(); } return; }
    if (pace > 0) { this.owed += pace; if (this.owed >= 1) { this.owed -= 1; this.pour(); } frame(pace); }
  }

  draw(e: GPUCommandEncoder, to?: GPUTexture): void { this.painter.draw(e, this.camera, to); }
}
