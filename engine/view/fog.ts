import haze from "./haze.wgsl";
import { run, type Easel } from "./easel";
import type { Grains } from "../ways/sight";
import type { Sight } from "./model";

/** Туман по клеткам: сколько гасит метр и сколько света доходит. */
export class Fog {
  private readonly pipe: GPUComputePipeline;
  private shelf: GPUBindGroup | null = null;
  private grid: GPUTexture | null = null;

  constructor(private readonly easel: Easel) { this.pipe = easel.count("haze", easel.plain(haze)); }

  show({ cells }: Sight, { memory }: Grains): void {
    this.grid?.destroy(); this.grid = this.easel.grid(cells);
    this.shelf = this.easel.over(this.pipe, { buffer: memory.store }, { buffer: memory.room }, this.grid.createView());
  }

  view(): GPUTextureView { return this.grid!.createView(); }

  update(work: GPUComputePassEncoder, whole: number[]): void { run(work, this.pipe, this.shelf!, ...whole); }
}
