import crust from "./crust.wgsl";
import fine from "./fine.wgsl";
import skin from "./skin.wgsl";
import splat from "./splat.wgsl";
import records from "../world/records.wgsl";
import { YARD } from "../world/records";
import { run, type Easel } from "./easel";
import type { Grains } from "../ways/sight";
import type { Sight } from "./model";

/** Поверхность вдвое мельче клеток физики: шаг частиц и есть полклетки. */
export const FINE = 2;

/** Поверхность жидкости по частицам и то, что картинке надо знать о каждой клетке. Тела рисует solids. */
export class Surface {
  private readonly pipes: readonly [GPUComputePipeline, GPUComputePipeline, GPUComputePipeline, GPUComputePipeline];
  private heap: GPUBuffer | null = null; private near: GPUBuffer | null = null; private crust: GPUTexture | null = null; private skin: GPUTexture | null = null;
  private shelves: readonly GPUBindGroup[] = []; private cells: readonly number[] = [];

  constructor(private readonly easel: Easel) {
    const make = (name: string, code: string, constants = {}) => easel.count(name, easel.plain(records + fine + code), constants);
    this.pipes = [make("note", splat, { task: 0 }), make("splat", splat, { task: 1 }), make("crust", crust), easel.count("skin", easel.plain(records + skin))];
  }

  show({ cells }: Sight, { memory }: Grains, twine: GPUTextureView): void {
    const { easel, pipes: [note, splat, lift, skin] } = this, size = cells.map(c => c * FINE), many = (n: readonly number[]) => n.reduce((a, b) => a * b); this.cells = cells;
    for (const old of [this.skin, this.crust, this.near, this.heap]) old?.destroy(); this.skin = easel.grid(cells); this.crust = easel.grid(size); this.heap = easel.store(many(size) * 4);
    this.near = easel.gpu.createBuffer({ size: many(cells) * YARD * 4, usage: GPUBufferUsage.STORAGE, mappedAtCreation: true });
    // Двойка – «было кадром раньше»: первый кадр очистит всё.
    const flags = new Int32Array(this.near.getMappedRange()); for (let i = 0; i < flags.length; i += YARD) flags[i] = 2; this.near.unmap();
    const at = (...names: (keyof Grains["memory"])[]) => names.map(n => ({ buffer: memory[n] })), heap = { buffer: this.heap }, near = { buffer: this.near }, drops = at("place", "mixes", "seen", "sheet");
    this.shelves = [easel.over(note, heap, near, ...drops), easel.over(splat, heap, near, ...drops), easel.over(lift, heap, near, this.crust.createView()), easel.over(skin, ...at("seen", "room"), this.skin.createView(), ...at("clump"), near, ...at("sheet"), twine)];
  }

  /** По клеткам: наполненность и где стенка. */
  coarse(): GPUTextureView { return this.skin!.createView(); }
  /** По полуклеткам: поверхность тонкой жидкости. */
  exact(): GPUTextureView { return this.crust!.createView(); }

  update(work: GPUComputePassEncoder, count: number, whole: number[]): void {
    const { pipes, shelves } = this, drops = Math.ceil(count / 64);
    run(work, pipes[0], shelves[0]!, drops); run(work, pipes[1], shelves[1]!, drops); run(work, pipes[2], shelves[2]!, ...this.cells.map(c => Math.ceil(c * FINE / 4))); run(work, pipes[3], shelves[3]!, ...whole);
  }
}
