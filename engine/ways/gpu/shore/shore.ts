import type { Vec3 } from "../../../math/vector";
import type { Scene } from "../../../world/scene";
import type { Drops, Grip, Hand, Puff } from "../../../world/world";
import type { Thing, Yard } from "../../../world/yard";
import { Law } from "../../cpu/law";
import type { Crowd, Flows, Health, Way } from "../../way";
import type { Pipes } from "../pipes";
import { Solver } from "../solver";
import { Coast } from "./coast";
import type { ShorePipes } from "./pipes";

/** Частицы тепла в теле стоят не реже, чем частицы воды: столько их на клетку вдоль стороны. */
const PER_SIDE = 2;
/** Как быстро держатель ведёт тело, м/с. */
const ARM = 0.15;

/** Мир, где есть и текучее, и тела. Текучее и тепло ведёт solver, тела – law, встречаются они в coast. Кадр: тела проживают его со всем, кроме воды, вода – вместе с телами, и ответ видеокарты ждёт следующего кадра (docs/core-one-core.md). */
export class Shore implements Way, Flows {
  readonly solver: Solver; readonly law: Law; private coast!: Coast;
  /** Видеокарта ещё не ответила, что стало с телами: дальше нельзя. */
  waits: Promise<void> | null = null;
  /** Держатель: которое тело, где его середина и куда её ведут. */
  readonly hold: Grip | null; private readonly from: Vec3; private time = 0;
  constructor(gpu: GPUDevice, pipes: { grains: Pipes; shore: ShorePipes }, scene: Scene, yard: Yard) {
    const law = this.law = new Law(gpu, yard, scene, scene.size / PER_SIDE); this.hold = scene.grip && { ...scene.grip }; this.from = this.hold?.at ?? [0, 0, 0];
    this.solver = new Solver(gpu, pipes.grains, scene, memory => this.coast = new Coast(gpu, pipes.shore, memory, law, scene.cells, () => this.solver.count)); this.settle();
  }

  get count(): number { return this.solver.count + this.law.count; }
  get edition(): number { return this.solver.edition + this.law.edition; }
  get layout(): number { return this.solver.layout + this.law.layout; }
  get full(): boolean { return this.solver.full || this.law.full; }
  async crowd(): Promise<Crowd> { const [a, b] = await Promise.all([this.solver.crowd(), this.law.crowd()]); return { objects: a.objects + b.objects, particles: a.particles + b.particles }; }
  get sight() { return { ...this.solver.sight, ...this.law.sight }; }
  get notes() { return this.law.notes; }

  readonly flows = this;
  get warm(): boolean { return this.solver.warm; }
  get hand(): Hand | null { return this.solver.hand; }
  set hand(v: Hand | null) { this.solver.hand = v; }
  add(more: Drops): void { this.solver.add(more); }
  breathe(puff: Puff): void { this.solver.breathe(puff); }
  air(warmth: number): void { this.solver.air(warmth); }
  audit() { return this.solver.audit(); }

  put(thing: Thing): void { this.law.put(thing); this.settle(); }
  /** Новым телам – их частицы тепла. */
  private settle(): void { for (const more of this.law.born()) { const first = this.solver.count; this.solver.add(more); this.law.mated(first, this.solver.count - first); } }
  async health(): Promise<Health> { const [a, b] = await Promise.all([this.solver.health(), this.law.health()]); return { firm: b.firm, gone: a.gone + b.gone, bad: a.bad + b.bad, lost: a.lost + b.lost }; }
  save(): Promise<null> { return this.solver.save(); }
  load(): never { return this.solver.load(); }

  frame(encoder: GPUCommandEncoder, part = 1): void {
    if (this.waits) return; const { law, coast, solver, hold } = this, { course } = hold ?? {}; if (course) hold!.to = course(this.time + part / 60).map((v, a) => v + this.from[a]!) as Vec3;
    const way = hold ? hold.to.map((v, a) => v - hold.at[a]!) : [0, 0, 0], far = Math.hypot(...way), pace = far > 0 ? Math.min(course ? Infinity : ARM, far / (part / 60)) / far : 0, lead = way.map(v => v * pace) as Vec3;
    if (hold) law.lead(lead); const lived = law.live(part / 60); if (lived <= 0) return; this.time += lived; if (hold) hold.at = hold.at.map((v, a) => v + lead[a]! * lived) as Vec3;
    coast.load(law.afloat(lived)); solver.frame(encoder, lived * 60);
    this.waits = coast.answer(encoder, solver.warm).then(heard => { if (heard) law.hear(heard); }, () => { /* сцену закрыли раньше, чем пришёл ответ */ }).then(() => { this.waits = null; });
  }
  free(): void { this.coast.free(); this.solver.free(); this.law.free(); }
}
