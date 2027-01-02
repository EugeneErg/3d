import { Camera } from "../math/camera";
import type { Vec3 } from "../math/vector";
import type { Light } from "../matter/lights";
import { hang } from "../view/lamp";
import { Painter } from "../view/painter";
import { Ways } from "../ways/ways";
import type { Way } from "../ways/way";
import { breath, type Pour, stream, tossed } from "../world/acts";
import type { Scene, Tool } from "../world/scene";
import type { Drops, Hand } from "../world/world";
import { Diary } from "./diary";

/** На какой высоте над кучей рука, из которой сыплют, м. */
const HAND = 0.2;
/** Сцена, что сейчас идёт: ядро, картинка, глаз и ход времени. О кнопках и пальцах не знает. */
export class Stage {
  readonly painter: Painter;
  readonly camera = new Camera([0, 0, 0], 3, 0, 0);
  scene!: Scene;
  /** Кто ведёт мир. Что внутри, частицы или тела, странице знать незачем. */
  way!: Way;
  readonly diary = new Diary();
  /** Во сколько раз время мира идёт быстрее настоящего. */
  pace = 1;
  /** Кто-то ведёт сцену сам: обычный ход стоит. */
  busy = false;
  /** Кого позвать, когда сцена сменилась. */
  readonly changed: (() => void)[] = [];
  /** Что делает палец; нет ничего – толкает. */
  tool: Tool | null = null;
  private flow: { jet: (at: Vec3) => void; at: Vec3 } | null = null;
  private readonly ways: Ways;
  private frames = 0;
  private owed = 0;

  constructor(readonly gpu: GPUDevice, readonly canvas: HTMLCanvasElement, context: GPUCanvasContext, readonly format: GPUTextureFormat) {
    this.ways = new Ways(gpu); this.painter = new Painter(gpu, context, format);
  }

  build(scene: Scene, light: Light, keepLook = false): void {
    (this.way as Way | undefined)?.free(); this.scene = scene; this.way = this.ways.begin(scene); this.painter.show(scene, this.way.sight); this.diary.begin();
    this.shine(light);
    this.frames = 0; this.owed = 0; this.flow = null;
    if (!keepLook) { const { camera } = this; camera.look = scene.look; camera.distance = scene.distance; camera.turn = scene.turn; camera.tilt = scene.tilt; }
    for (const tell of this.changed) tell();
  }

  /** Собирает впрок программы для других сцен. Не выйдет – соберутся, когда понадобятся, и там же скажут, что не так. */
  async prepare(): Promise<void> { await this.painter.prepare(); await this.ways.prepare(); }

  /** Ставит источник света на его место в сцене. */
  shine(light: Light): void { this.painter.lamp = { light, at: hang(light, this.scene) }; }

  /** Доливает то, что положено на этот кадр мира. */
  pour(): void {
    const { scene } = this, falls = scene.falls?.(this.frames), more = scene.pour(this.frames++, scene.gravity); if (falls) this.way.put(falls);
    if (scene.sows) this.way.sow?.(scene.sows());
    for (const puff of scene.breathes?.() ?? []) this.way.flows?.breathe(puff);
    if (more) this.way.flows?.add(more);
    this.flow?.jet(this.flow.at);
  }

  /** Палец с инструментом коснулся точки at; eye – откуда смотрят. */
  use(at: Vec3, eye = this.camera.eye): void {
    const { tool, scene } = this; if (!tool) return; this.diary.note("use", scene.tools.indexOf(tool), at, eye);
    if (tool.kind === "throw") this.way.put(tossed(tool, scene, eye, at)); else if (tool.kind === "breathe") this.flow = { jet: to => this.way.flows?.breathe(breath(tool, scene, eye, to)), at }; else if (tool.kind === "pour") this.flow = { jet: this.pourer(tool), at };
  }
  /** Чем льёт палец: частицами или прямо на кучу. */
  private pourer(tool: Pour): (at: Vec3) => void {
    const { way, scene } = this; if (way.sow) return at => way.sow!({ source: 1, at: [at[0], Math.min(at[1] + HAND, scene.reach.high[1]), at[2]], radius: tool.radius, speed: tool.speed, seconds: 1 / 60 });
    const jet = stream(tool, scene); return at => way.flows?.add(jet(this.frames, at));
  }
  /** Палец ведёт струю; ничего – убрали. */
  lead(at: Vec3 | null): void { if (this.flow) { this.diary.note("lead", at); if (at) this.flow.at = at; else this.flow = null; } }
  /** Рука толкает; ничего – отпустила. */
  push(hand: Hand | null): void { const { flows } = this.way; if (flows && (hand || flows.hand)) { this.diary.note("push", hand); flows.hand = hand; } }
  /** Держатель ведёт кусок к точке to, но не дальше, чем ему можно. */
  guide(to: Vec3): void { const hold = this.way.flows?.hold; if (hold) { this.diary.note("guide", to); hold.to = to.map((v, a) => Math.min(hold.high[a]!, Math.max(hold.low[a]!, v))) as Vec3; } }
  /** Воздух комнаты стал такой температуры, К. */
  air(warmth: number): void { this.diary.note("air", warmth); this.way.flows?.air(warmth); }

  /** Двигает мир на кадр экрана: медленнее – меньшим куском, быстрее – несколькими кадрами мира. Каждый отправляем отдельно: у кадров разный шаг, а паспорт мира на видеокарте один. */
  advance(): void {
    const { pace, way, gpu } = this; if (way.waits) return; const frame = (part?: number) => { const e = gpu.createCommandEncoder(); way.frame(e, part); gpu.queue.submit([e.finish()]); this.diary.time += part ?? 1; };
    if (pace >= 1) { for (let k = 0; k < pace && !way.waits; k++) { this.pour(); frame(); } return; }
    if (pace > 0) { this.owed += pace; if (this.owed >= 1) { this.owed -= 1; this.pour(); } frame(pace); }
  }

  draw(e: GPUCommandEncoder, to?: GPUTexture): void { this.painter.draw(e, this.camera, to); }
}
