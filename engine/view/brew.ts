import brew from "./brew.wgsl";
import records from "../world/records.wgsl";
import { run, type Easel } from "./easel";
import type { Grains } from "../ways/sight";
import type { Sight } from "./model";

/** Чисел на клетку, см. brew.wgsl. */
const ROW = 8;

/** Чем разные жидкости одной сцены отличаются на просвет. Если жидкость одна и прозрачная, считать нечего. */
export class Brew {
  private readonly wipe: GPUComputePipeline; private readonly pour: GPUComputePipeline; private readonly settle: GPUComputePipeline;
  private grid: GPUTexture | null = null; private clouds: GPUTexture | null = null; private sums: GPUBuffer | null = null; private shelves: GPUBindGroup[] = []; private readonly kinds: GPUBuffer;
  /** Больше ли в сцене одной жидкости, считая те, что в ней только нальют, или есть мутная. */
  many = false;

  constructor(private readonly easel: Easel) {
    const module = easel.plain(records + brew), make = (entryPoint: string) => easel.gpu.createComputePipeline({ label: entryPoint, layout: "auto", compute: { module, entryPoint } });
    this.wipe = make("wipe"); this.pour = make("pour"); this.settle = make("settle"); this.kinds = easel.gpu.createBuffer({ size: 288, usage: GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST });
  }

  show({ cells, kinds, pours, puts, tools }: Sight, { memory }: Grains, nearest: GPUBuffer): void {
    const { easel } = this; const made = new Set([...pours.flatMap((part, k) => part > 0 ? [k] : []), ...puts.filter(d => d.made !== undefined && d.warmth >= kinds[d.made]!.melts).map(d => d.made!), ...tools.flatMap(t => t.kind === "pour" ? [kinds.indexOf(t.stuff)] : [])]); this.many = made.size > 1 || [...made].some(k => kinds[k]!.scatters);
    this.grid?.destroy(); this.clouds?.destroy(); this.sums?.destroy(); const size = this.many ? cells : [1, 1, 1]; this.grid = easel.grid(size); this.clouds = easel.grid(size); this.sums = easel.store(size[0]! * size[1]! * size[2]! * ROW * 4);
    const rows = Array.from({ length: 8 }, (_, k) => kinds[k] ? [...kinds[k]!.absorbs, kinds[k]!.bends, ...kinds[k]!.scatters ?? [0, 0, 0], 0] : [0, 0, 0, 1, 0, 0, 0, 0]), usual = [0, 1, 2, 3, 4, 5, 6, 7].map(c => pours.reduce((s, part, k) => s + part * rows[k]![c]!, 0));
    easel.gpu.queue.writeBuffer(this.kinds, 0, new Float32Array([...rows.flat(), ...usual]));
    const field = { buffer: easel.field }, table = { buffer: this.kinds }, sums = { buffer: this.sums };
    this.shelves = [easel.bind(this.wipe, { 0: field, 2: sums }), easel.bind(this.pour, { 0: field, 1: table, 2: sums, 3: { buffer: memory.place }, 4: { buffer: memory.mixes } }), easel.bind(this.settle, { 0: field, 1: table, 2: sums, 4: { buffer: memory.mixes }, 5: this.grid.createView(), 7: this.clouds.createView(), 6: { buffer: nearest } })];
  }

  view(): GPUTextureView { return this.grid!.createView(); }
  /** Сколько света рассеивает метр. */
  murk(): GPUTextureView { return this.clouds!.createView(); }
  update(work: GPUComputePassEncoder, count: number, whole: number[]): void { if (!this.many) return; run(work, this.wipe, this.shelves[0]!, ...whole); run(work, this.pour, this.shelves[1]!, Math.ceil(count / 64)); run(work, this.settle, this.shelves[2]!, ...whole); }
}
