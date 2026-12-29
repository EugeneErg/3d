import { numbersIn } from "../../../math/shared";
import type { Vec3 } from "../../../math/vector";
import type { Bodies } from "../bodies/bodies";
import type { Firm } from "../firm";
import type { Memory } from "../memory";
import type { ShorePipes } from "./pipes";
import shore from "./shore.wgsl";

/** Чисел в записи точки и в начале полки, см. shore.wgsl. */
const of = numbersIn(shore), POINT = 8, HEAD = 4 + of("STARTS");

/** Тела глазами воды: занимают место на сетке, получают давление и трение и едут своим ходом. */
export class Coast implements Firm {
  readonly apart = true;
  private readonly points: GPUBuffer; private readonly works: GPUBuffer; private readonly laying: GPUBindGroup; private readonly acting: GPUBindGroup; private readonly giving: GPUBindGroup; private readonly letting: GPUBindGroup;
  private readonly all: Vec3; private readonly packs: number;
  /** Точки расставлены в этом кадре. Форма меняется только от излома, поэтому чаще не нужно. */
  private laid = false;

  /** crowd – сколько сейчас частиц воды. */
  constructor(gpu: GPUDevice, private readonly pipes: ShorePipes, { world, place, clump, press, before, pile, room }: Memory, private readonly bodies: Bodies, cells: Vec3, rest: number, private readonly crowd: () => number) {
    const { STORAGE, INDIRECT, COPY_SRC } = GPUBufferUsage;
    // Твёрдого не больше, чем помещается в сосуде.
    this.points = gpu.createBuffer({ size: (HEAD + cells[0] * cells[1] * cells[2] * rest * POINT) * 4, usage: STORAGE | COPY_SRC }); this.works = gpu.createBuffer({ size: 12, usage: STORAGE | INDIRECT });
    const group = (fourth: GPUBuffer) => gpu.createBindGroup({ layout: pipes.layout, entries: [world, bodies.body, bodies.shape, clump, fourth, before, pile, this.points, room].map((buffer, binding) => ({ binding, resource: { buffer } })) });
    this.laying = group(this.works); this.acting = group(press); this.giving = group(bodies.crowded); this.letting = group(place); this.all = cells.map(n => Math.ceil((n + 1) / 4)) as Vec3; this.packs = Math.ceil(bodies.slots / 64);
  }

  begin(part: number, steps: number): void { this.laid = false; this.bodies.begin(part, steps); }
  enter(pass: GPUComputePassEncoder): void {
    const { pipes } = this;
    if (!this.laid) { this.laid = true; pass.setBindGroup(0, this.laying); pass.setPipeline(pipes.lay); pass.dispatchWorkgroups(1); this.act(pass); this.each(pass, pipes.sound); } else this.act(pass);
    this.each(pass, pipes.enter);
  }
  stamp(pass: GPUComputePassEncoder): void { const { pipes, all, packs } = this; this.act(pass); pass.setPipeline(pipes.wipe); pass.dispatchWorkgroups(...all); this.run(pass, pipes.row, packs); this.each(pass, pipes.stand); }
  lean(pass: GPUComputePassEncoder): void { this.act(pass); this.each(pass, this.pipes.lean); }
  move(pass: GPUComputePassEncoder, flows: boolean): void {
    const { pipes, packs } = this;
    if (flows) { this.act(pass); this.each(pass, pipes.rub); pass.setBindGroup(0, this.giving); this.run(pass, pipes.take, packs); }
    this.bodies.step(pass); if (flows) { this.act(pass); this.run(pass, pipes.prop, packs); }
  }
  clear(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.letting); this.run(pass, this.pipes.out, Math.ceil(this.crowd() / 64)); }
  free(): void { this.points.destroy(); this.works.destroy(); }

  private act(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.acting); }
  private run(pass: GPUComputePassEncoder, pipe: GPUComputePipeline, packs: number): void { pass.setPipeline(pipe); pass.dispatchWorkgroups(packs); }
  /** По всем точкам: сколько их, знает видеокарта. */
  private each(pass: GPUComputePassEncoder, pipe: GPUComputePipeline): void { pass.setPipeline(pipe); pass.dispatchWorkgroupsIndirect(this.works, 0); }
}
