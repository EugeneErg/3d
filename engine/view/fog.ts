import haze from "./haze.wgsl";
import { run, type Easel } from "./easel";
import type { Grains } from "../ways/sight";
import type { Sight } from "./model";

/** Как крупинки каждого вещества видны в воздухе, по порядку haze.wgsl. Крупная гасит вдвое больше своего сечения: 3/(плотность · поперечник) на килограмм. */
const floatsOf = ({ kinds }: Sight): number[] => Array.from({ length: 8 }, (_, k) => { const m = kinds[k], f = m?.floats; return [f ? f.stops ?? 3 / (f.grit * f.speck) : 0, f?.ahead ?? DROPS, 0, 0, ...(f?.glints ?? [1, 1, 1]), 0, ...(m?.tint ?? [1, 1, 1]), 0]; }).flat();
/** Капли тумана шлют свет почти прямо. */
const DROPS = 0.85;

/** Всё, что висит в воздухе, по клеткам: сколько гасит метр, что из этого рассеивает, сколько света доходит; и слой, что лёг на стенки. */
export class Fog {
  private readonly pipe: GPUComputePipeline;
  private shelf: GPUBindGroup | null = null;
  private grids: GPUTexture[] = []; private readonly floats: GPUBuffer;

  constructor(private readonly easel: Easel) { this.floats = easel.gpu.createBuffer({ size: 8 * 48, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST }); this.pipe = easel.count("haze", easel.plain(haze)); }

  show(scene: Sight, { memory }: Grains): void {
    for (const g of this.grids) g.destroy(); this.grids = [0, 1, 2].map(() => this.easel.grid(scene.cells)); this.easel.gpu.queue.writeBuffer(this.floats, 0, new Float32Array(floatsOf(scene)));
    this.shelf = this.easel.over(this.pipe, { buffer: memory.store }, { buffer: memory.room }, this.grids[0]!.createView(), { buffer: this.floats }, this.grids[1]!.createView(), this.grids[2]!.createView());
  }

  view(): GPUTextureView { return this.grids[0]!.createView(); }
  smog(): GPUTextureView { return this.grids[1]!.createView(); }
  rug(): GPUTextureView { return this.grids[2]!.createView(); }

  update(work: GPUComputePassEncoder, whole: number[]): void { run(work, this.pipe, this.shelf!, ...whole); }
}
