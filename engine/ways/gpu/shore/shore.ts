import type { Vec3 } from "../../../math/vector";
import type { Throw } from "../../../world/acts";
import type { Scene } from "../../../world/scene";
import type { Yard } from "../../../world/yard";
import { Law } from "../../cpu/law";
import type { Crowd, Health, Way } from "../../way";
import type { Pipes } from "../pipes";
import { Solver } from "../solver";
import { Coast } from "./coast";
import type { ShorePipes } from "./pipes";

/** Точки тела стоят не реже, чем частицы воды: столько их на клетку вдоль стороны. */
const PER_SIDE = 2;

/** Мир, где есть и вода, и тела. Воду ведёт solver, тела – law, встречаются они в coast. Кадр: тела проживают его со всем, кроме воды, вода – вместе с телами, и ответ воды ждёт следующего кадра (docs/core-one-core.md). */
export class Shore implements Way {
  readonly solver: Solver; readonly law: Law; private coast!: Coast;
  /** Вода ещё не ответила, что стало с телами: дальше нельзя. */
  waits: Promise<void> | null = null;
  constructor(gpu: GPUDevice, pipes: { grains: Pipes; shore: ShorePipes }, scene: Scene, yard: Yard) {
    const law = this.law = new Law(gpu, yard, scene); law.bathe(scene.size / PER_SIDE);
    this.solver = new Solver(gpu, pipes.grains, scene, memory => this.coast = new Coast(gpu, pipes.shore, memory, law, scene.cells, () => this.solver.count));
  }

  get count(): number { return this.solver.count + this.law.count; }
  get edition(): number { return this.solver.edition + this.law.edition; }
  get layout(): number { return this.solver.layout + this.law.layout; }
  get full(): boolean { return this.solver.full || this.law.full; }
  async crowd(): Promise<Crowd> { const [a, b] = await Promise.all([this.solver.crowd(), this.law.crowd()]); return { objects: a.objects + b.objects, particles: a.particles + b.particles }; }
  get sight() { return { ...this.solver.sight, ...this.law.sight }; }
  get flows() { return this.solver.flows; }
  get notes() { return this.law.notes; }

  toss(tool: Throw, eye: Vec3, to: Vec3): void { this.law.toss(tool, eye, to); }
  async health(): Promise<Health> { const [a, b] = await Promise.all([this.solver.health(), this.law.health()]); return { firm: a.firm + b.firm, gone: a.gone + b.gone, bad: a.bad + b.bad, lost: a.lost + b.lost }; }
  save(): Promise<null> { return this.solver.save(); }
  load(): never { return this.solver.load(); }

  frame(encoder: GPUCommandEncoder, part = 1): void {
    if (this.waits) return; const { law, coast, solver } = this, lived = law.live(part / 60); if (lived <= 0) return;
    coast.load(law.afloat(lived)); solver.frame(encoder, lived * 60);
    this.waits = coast.answer(encoder).then(heard => { if (heard) law.hear(heard); }, () => { /* сцену закрыли раньше, чем пришёл ответ */ }).then(() => { this.waits = null; });
  }
  free(): void { this.coast.free(); this.solver.free(); this.law.free(); }
}
