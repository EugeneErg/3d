import hollow from "./hollow.wgsl";
import { run, type Easel } from "./easel";
import type { Sight } from "./model";

/** Где в сцене пусто: по блокам, чтобы лучи не шли пустым воздухом клетка за клеткой. */
export class Hollow {
  private readonly pipe: GPUComputePipeline;
  private shelf: GPUBindGroup | null = null; private grid: GPUTexture | null = null; private size: number[] = [];

  constructor(private readonly easel: Easel) { this.pipe = easel.count("hollow", easel.plain(hollow)); }

  show({ cells }: Sight, skin: GPUTextureView, haze: GPUTextureView): void {
    this.size = cells.map(c => Math.ceil(c / 4)); this.grid?.destroy(); this.grid = this.easel.grid(this.size);
    this.shelf = this.easel.bind(this.pipe, { 1: skin, 2: haze, 3: this.grid.createView() });
  }

  view(): GPUTextureView { return this.grid!.createView(); }

  update(work: GPUComputePassEncoder): void { run(work, this.pipe, this.shelf!, ...this.size.map(n => Math.ceil(n / 4))); }
}
