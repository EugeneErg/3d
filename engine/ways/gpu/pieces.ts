import { read } from "../../device/read";
import { BODIES, ROW, WIDTH } from "../../world/records";
import type { Clumps } from "./clumps";
import type { Firm } from "./firm";
import type { Memory } from "./memory";

/** Куски из частиц: частица помнит, чья она, а кусок каждый шаг складывается из своих. */
export class Pieces implements Firm {
  readonly apart = false;
  private readonly all: readonly [number, number, number];
  /** crowd – сколько сейчас пачек частиц. */
  constructor(private readonly clumps: Clumps, private readonly memory: Memory, [x, y, z]: readonly [number, number, number], private readonly crowd: () => number) { this.all = [Math.ceil((x + 1) / 4), Math.ceil((y + 1) / 4), Math.ceil((z + 1) / 4)]; }

  /** Сколько кусков было на последнем шаге: счёт лежит в строке за таблицей (label.wgsl). */
  async many(gpu: GPUDevice): Promise<number> { const { clump, nodes } = this.memory, [n] = new Uint32Array(await read(gpu, clump, 4, (nodes * WIDTH + BODIES * ROW) * 4)); return Math.min(n!, BODIES); }

  stamp(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.memory.tasks.clumps); pass.setPipeline(this.clumps.stamp); pass.dispatchWorkgroups(this.crowd()); }
  lean(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.memory.tasks.lean); pass.setPipeline(this.clumps.lean); pass.dispatchWorkgroups(this.crowd()); }
  move(pass: GPUComputePassEncoder, flows: boolean): void {
    const { clumps, memory: { tasks, work } } = this, run = (pipe: GPUComputePipeline, ...n: number[]) => { pass.setPipeline(pipe); pass.dispatchWorkgroups(n[0]!, n[1], n[2]); };
    pass.setBindGroup(0, tasks.clumps); if (flows) run(clumps.shove, this.crowd());
    clumps.move(run, pipe => { pass.setPipeline(pipe); pass.dispatchWorkgroupsIndirect(work, 24); }, pipe => { pass.setBindGroup(0, tasks.muster); run(pipe, 1); pass.setBindGroup(0, tasks.clumps); }, this.all, this.crowd());
  }
}
