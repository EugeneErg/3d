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
/** Сколько чисел копится в узле поверхности: для жидкости и сверх того для твёрдого. */
const WET = 1, FIRM = 12;

/** Поверхность тел по частицам и то, что картинке надо знать о каждой клетке. */
export class Surface {
  /** Три программы для сцен, где есть только жидкость, и три – где есть и твёрдое. */
  private readonly pipes: GPUComputePipeline[][];
  private readonly skinPipes: GPUComputePipeline[];
  /** Держат форму тела, а не частицы: кожу воды рядом с ними считают иначе. */
  private get skinPipe(): GPUComputePipeline { return this.skinPipes[Number(this.model.firmly && !this.model.freezes)]!; }
  private firm = false;
  private heap: GPUBuffer | null = null; private near: GPUBuffer | null = null; private crust: GPUTexture | null = null; private plane: GPUTexture | null = null; private skin: GPUTexture | null = null; private owner: GPUTexture | null = null;
  private shelves: GPUBindGroup[] = []; private skinShelf: GPUBindGroup | null = null;
  private model!: Grains; private cells: readonly number[] = [];

  constructor(private readonly easel: Easel) {
    this.skinPipes = [0, 1].map(bodies => easel.count("skin", easel.plain(records + skin), { bodies }));
    this.pipes = [WET, WET + FIRM].map((SLOTS, freezes) => {
      const make = (name: string, code: string, constants = {}) => easel.count(`${name}${freezes ? " для твёрдого" : ""}`, easel.plain(records + fine + code), { SLOTS, freezes, ...constants });
      return [make("note", splat, { task: 0 }), make("splat", splat, { task: 1 }), make("crust", crust)];
    });
  }

  show({ cells }: Sight, model: Grains): void {
    this.model = model; this.cells = cells; this.skin?.destroy(); this.skin = this.easel.grid(cells); this.lay();
  }

  /** Заводит память. Ещё раз – когда в сцене впервые появилось твёрдое: ему нужно больше чисел на узел. */
  private lay(): void {
    const { easel, model: { memory, freezes } } = this, size = this.cells.map(c => c * FINE), many = (n: readonly number[]) => n.reduce((a, b) => a * b);
    this.crust?.destroy(); this.crust = easel.grid(size); this.plane?.destroy(); this.plane = easel.grid(size); this.owner?.destroy(); this.owner = easel.grid(freezes ? size : [1, 1, 1], "r32uint"); this.firm = freezes;
    this.near?.destroy(); this.near = easel.gpu.createBuffer({ size: many(this.cells) * YARD * 4, usage: GPUBufferUsage.STORAGE, mappedAtCreation: true });
    // Двойка – «было кадром раньше»: первый кадр очистит всё.
    const flags = new Int32Array(this.near.getMappedRange()); for (let i = 0; i < flags.length; i += YARD) flags[i] = 2; this.near.unmap();
    this.heap?.destroy(); this.heap = easel.store(many(size) * (WET + (freezes ? FIRM : 0)) * 4);
    const [note, splat, lift] = this.pipes[Number(freezes)]!, at = (...names: (keyof Grains["memory"])[]) => names.map(n => ({ buffer: memory[n] })), heap = { buffer: this.heap }, near = { buffer: this.near };
    const drops = at("place", "mixes", "seen", "room", "shape");
    this.shelves = [easel.over(note!, heap, near, ...drops), easel.over(splat!, heap, near, ...drops), easel.over(lift!, heap, near, this.crust.createView(), this.plane.createView(), ...at("place", "shape"), this.owner.createView())];
    this.skinShelf = easel.over(this.skinPipe, ...at("seen", "room"), this.skin!.createView(), ...at("clump", "flow"), near);
  }

  /** По клеткам: где стенка, где кусок и чей. */
  coarse(): GPUTextureView { return this.skin!.createView(); }
  /** По полуклеткам: сама поверхность. */
  exact(): GPUTextureView { return this.crust!.createView(); }

  /** Там же: грань твёрдого у каждого узла. */
  planes(): GPUTextureView { return this.plane!.createView(); }

  /** Там же: чья это грань – номер частицы плюс один. */
  owners(): GPUTextureView { return this.owner!.createView(); }

  /** До update: смена памяти меняет и то, что привязано. */
  ready(): void { if (this.model.freezes !== this.firm) this.lay(); }

  update(work: GPUComputePassEncoder, count: number, whole: number[]): void {
    const [note, splat, lift] = this.pipes[Number(this.firm)]!, drops = Math.ceil(count / 64);
    run(work, note!, this.shelves[0]!, drops); run(work, splat!, this.shelves[1]!, drops);
    run(work, lift!, this.shelves[2]!, ...this.cells.map(c => Math.ceil(c * FINE / 4)));
    run(work, this.skinPipe, this.skinShelf!, ...whole);
  }
}
