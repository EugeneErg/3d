import type { Vec3 } from "../../../math/vector";
import type { Throw } from "../../../world/acts";
import type { Scene } from "../../../world/scene";
import type { Yard } from "../../../world/yard";
import type { Crowd, Health, Way } from "../../way";
import { Bodies } from "../bodies/bodies";
import type { BodyPipes } from "../bodies/pipes";
import type { Pipes } from "../pipes";
import { Solver } from "../solver";
import { Coast } from "./coast";
import type { ShorePipes } from "./pipes";

/** Мир, где есть и вода, и тела. Воду ведёт solver, тела – bodies, встречаются они в coast. */
export class Shore implements Way {
  readonly solver: Solver; readonly bodies: Bodies; private coast!: Coast;
  constructor(gpu: GPUDevice, pipes: { grains: Pipes; things: BodyPipes; shore: ShorePipes }, scene: Scene, yard: Yard) {
    const bodies = this.bodies = new Bodies(gpu, pipes.things, yard, scene);
    this.solver = new Solver(gpu, pipes.grains, scene, memory => this.coast = new Coast(gpu, pipes.shore, memory, bodies, scene.cells, scene.rest, () => this.solver.count));
    for (const t of yard.things) bodies.add(t);
  }

  get count(): number { return this.solver.count + this.bodies.count; }
  get edition(): number { return this.solver.edition + this.bodies.edition; }
  get layout(): number { return this.solver.layout + this.bodies.layout; }
  get full(): boolean { return this.solver.full || this.bodies.full; }
  async crowd(): Promise<Crowd> { const [a, b] = await Promise.all([this.solver.crowd(), this.bodies.crowd()]); return { objects: a.objects + b.objects, particles: a.particles + b.particles }; }
  get sight() { return { ...this.solver.sight, ...this.bodies.sight }; }
  get flows() { return this.solver.flows; }

  toss(tool: Throw, eye: Vec3, to: Vec3): void { this.bodies.toss(tool, eye, to); }
  async health(): Promise<Health> { const [a, b] = await Promise.all([this.solver.health(), this.bodies.health()]); return { firm: a.firm + b.firm, gone: a.gone + b.gone, bad: a.bad + b.bad, lost: a.lost + b.lost }; }
  save(): Promise<null> { return this.solver.save(); }
  load(): never { return this.solver.load(); }

  frame(encoder: GPUCommandEncoder, part = 1): void { this.solver.frame(encoder, part); this.bodies.end(encoder); }
  free(): void { this.coast.free(); this.solver.free(); this.bodies.free(); }
}
