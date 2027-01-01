import records from "../world/records.wgsl";
import thread from "../world/thread.wgsl";
import type { Grains } from "../ways/sight";
import { run, type Easel } from "./easel";
import type { Sight } from "./model";
import twine from "./twine.wgsl";

/** Сплошные струи: ось и радиус по клеткам. Если лить в сцене нечем, считать нечего. */
export class Twine {
  private readonly wipe: GPUComputePipeline; private readonly mark: GPUComputePipeline; private readonly spin: GPUComputePipeline;
  private grid: GPUTexture | null = null; private best: GPUBuffer | null = null; private shelves: GPUBindGroup[] = [];

  constructor(private readonly easel: Easel) {
    const module = easel.plain(records + thread + twine), make = (entryPoint: string) => easel.gpu.createComputePipeline({ label: entryPoint, layout: "auto", compute: { module, entryPoint } });
    this.wipe = make("wipe"); this.mark = make("mark"); this.spin = make("spin");
  }

  show({ cells }: Sight, { memory }: Grains): void {
    const { easel } = this; this.grid?.destroy(); this.best?.destroy(); this.grid = easel.grid(cells); this.best = easel.store(cells[0] * cells[1] * cells[2] * 4);
    const field = { buffer: easel.field }, best = { buffer: this.best }, [place, mixes, motion] = [memory.place, memory.mixes, memory.motion].map(buffer => ({ buffer }));
    this.shelves = [easel.bind(this.wipe, { 0: field, 4: best }), easel.bind(this.mark, { 0: field, 1: place!, 2: mixes!, 3: motion!, 4: best }), easel.bind(this.spin, { 0: field, 1: place!, 3: motion!, 4: best, 5: this.grid.createView() })];
  }

  view(): GPUTextureView { return this.grid!.createView(); }
  /** Чья отметка ближе: по ней узнают, какое вещество в нити между частицами. */
  nearest(): GPUBuffer { return this.best!; }
  update(work: GPUComputePassEncoder, count: number, whole: number[]): void { run(work, this.wipe, this.shelves[0]!, ...whole); run(work, this.mark, this.shelves[1]!, Math.ceil(count / 64)); run(work, this.spin, this.shelves[2]!, ...whole); }
}
