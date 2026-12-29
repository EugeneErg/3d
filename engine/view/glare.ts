import { ahead, type Maker } from "../device/build";
import nearest from "./nearest.wgsl";
import photons from "./photons.wgsl";
import settle from "./settle.wgsl";
import shade from "./shade.wgsl";
import path from "./path.wgsl";
import { PICTURE, run, type Easel, type Shelf } from "./easel";
import type { Matter } from "./matter";

/** Лучей света на сторону карты. */
export const RAYS = 512;
/** Раз во сколько кадров обновляется карта света: на одном лучи летят, на другом собираются. Вместе они задерживали бы каждый второй кадр. */
const EACH = 2;
/** Какая доля прошлого света остаётся на новом кадре: память глаза 0,1 с. */
const KEEPS = Math.exp(-EACH / 60 / 0.1);
/** За столько обновлений от прошлого света остаётся меньше сотой: если ничего не движется, дальше считать нечего. */
const ENOUGH = Math.ceil(Math.log(100) / (EACH / 60 / 0.1));
/** Сколько первых раз карта обновляется каждый кадр: свет новой сцены должен накопиться сразу. */
const HASTE = 8;

/** Доля карты света на этом кадре. */
export interface Turn { flies: boolean; lands: boolean }

/** Карта света: куда упали лучи источника, пройдя через воду и стекло, и что от него заслонено. */
export class Glare {
  /** Для каждого вида мира и каждого вида программы: первое препятствие и путь света. */
  private readonly flights = new Map<Matter, GPUComputePipeline[][]>(); private readonly nearest: GPUComputePipeline[]; private readonly settle: GPUComputePipeline[];
  private readonly rays: GPUBuffer; private readonly first: GPUBuffer; private readonly lit: GPUTexture[];
  private aloft = false; private stood = ""; private lay = ""; private air = 0; private calm = 0;
  /** Сколько раз подряд копится свет. С новой сценой – заново. */
  beat = 0;

  constructor(private readonly easel: Easel) {
    const both = [0, 1];
    this.nearest = both.map(down => easel.count("nearest", easel.sighted(nearest), { down }));
    this.settle = both.map(down => easel.count("settle", easel.sighted(settle), { keeps: KEEPS, down }));
    this.rays = easel.store(RAYS * RAYS * 48, GPUBufferUsage.COPY_DST); this.first = easel.store(RAYS * RAYS * 20);
    this.lit = both.map(() => easel.gpu.createTexture({ size: [RAYS, RAYS, 2], format: PICTURE, usage: GPUTextureUsage.STORAGE_BINDING | GPUTextureUsage.TEXTURE_BINDING }));
  }

  private flight(matter: Matter): GPUComputePipeline[] {
    let all = this.flights.get(matter); if (!all) { all = this.flown(matter); this.flights.set(matter, all); } return all[matter.variant]!;
  }
  private flown(matter: Matter, maker?: Maker): GPUComputePipeline[][] { const module = this.easel.sighted(path + matter.code + shade + photons); return matter.variants.map(v => [0, 1].map(task => this.easel.count("photons", module, { task, ...v }, maker))); }
  /** Собирает программы для такого мира впрок. */
  async prepare(matter: Matter): Promise<void> { const all = await ahead(this.easel.gpu, make => this.flown(matter, make)); if (!this.flights.has(matter)) this.flights.set(matter, all); }

  restart(): void { this.beat = 0; this.aloft = false; this.stood = ""; this.lay = ""; }
  /** Что делать с картой на этом кадре: flies – пускать лучи, lands – собирать пущенные. lay – чем заданы источник и преграды: пока они те же, карта досчитывается и замирает. air – которое состояние воздуха: сменилось – хватит одного обновления. */
  due(lay: string, air: number): Turn {
    if (lay !== this.lay) { this.lay = lay; this.calm = 0; } else if (air !== this.air) this.calm = Math.min(this.calm, ENOUGH - 1);
    this.air = air;
    const haste = this.beat < HASTE; return { flies: !this.aloft && this.calm < ENOUGH, lands: this.aloft || haste && this.calm < ENOUGH };
  }
  /** Свет больше не меняется. */
  get settled(): boolean { return this.calm >= ENOUGH && !this.aloft; }
  private sheet(n: number): GPUTextureView { return this.lit[n % 2]!.createView({ dimension: "2d-array" }); }
  /** Последняя готовая карта. */
  last(): GPUTextureView { return this.sheet(this.beat + 1); }

  clear(encoder: GPUCommandEncoder): void { encoder.clearBuffer(this.rays, 0, RAYS * RAYS * 24); }

  /** stands – чем задано положение источника; null – препятствия движутся сами, и пересчитывать надо всегда. */
  update(work: GPUComputePassEncoder, matter: Matter, bars: Shelf, stands: string | null, { flies, lands }: Turn): void {
    const flight = this.flight(matter), past = this.last(), now = this.sheet(this.beat), rays = { buffer: this.rays }, first = { buffer: this.first }, all = { ...bars, ...matter.shelf(), 6: past, 7: rays, 8: first };
    const fly = (pipe: GPUComputePipeline, shelf: Shelf, wide = RAYS / 8) => run(work, pipe, this.easel.before(pipe, shelf), wide, wide);
    if (flies && (stands === null || stands !== this.stood)) { this.stood = stands ?? ""; fly(flight[0]!, all); for (const pipe of this.nearest) fly(pipe, { 8: first }); }
    if (flies) { fly(flight[1]!, all, RAYS / 16); this.aloft = true; }
    if (!lands) return; this.aloft = false; for (const pipe of this.settle) fly(pipe, { 6: past, 7: rays, 8: first, 9: now });
    this.beat++; this.calm++;
  }
}
