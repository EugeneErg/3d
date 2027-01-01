import grid from "./grid.wgsl";
import only from "./grid_only.wgsl";
import { Brew } from "./brew";
import { Fog } from "./fog";
import { Hollow } from "./hollow";
import { FINE, Surface } from "./surface";
import type { Easel, Shelf } from "./easel";
import type { Matter } from "./matter";
import type { Grains } from "../ways/sight";
import type { Sight } from "./model";
import { densityOf } from "../world/world";

/** Мир из частиц: поверхность, туман и пустые места по клеткам. */
export class Grid implements Matter<Grains> {
  readonly part = grid; readonly code = this.part + only; readonly variants = [{ firm: 0 }, { firm: 1 }];
  private readonly surface: Surface; private readonly fog: Fog; private readonly hollow: Hollow; private readonly brew: Brew; private readonly soft: GPUSampler;
  private model!: Grains; private whole: number[] = [];

  constructor(private readonly easel: Easel) {
    this.surface = new Surface(easel); this.fog = new Fog(easel); this.hollow = new Hollow(easel); this.brew = new Brew(easel); this.soft = easel.gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }
  get variant(): number { return Number(this.model.freezes); }
  get foggy(): boolean { return this.model.windy; }
  get brews(): boolean { return this.brew.many; }

  show(scene: Sight, model: Grains): void {
    this.model = model; this.whole = scene.cells.map(c => Math.ceil(c / 4)); const raw = new ArrayBuffer(32);
    new Uint32Array(raw).set(scene.cells); new Float32Array(raw).set([scene.size, scene.dust, densityOf(scene)], 3); new Uint32Array(raw).set([0, FINE], 6);
    this.easel.gpu.queue.writeBuffer(this.easel.field, 0, raw);
    this.surface.show(scene, model); this.fog.show(scene, model); this.hollow.show(scene, this.surface.coarse(), this.fog.view()); this.brew.show(scene, model);
  }
  ready(): void { this.surface.ready(); }
  shelf(): Shelf { const { surface, fog, hollow, brew } = this; return { 2: surface.coarse(), 3: surface.exact(), 4: fog.view(), 5: this.soft, 10: surface.planes(), 14: hollow.view(), 18: brew.view() }; }
  own(): Shelf { return { 11: this.surface.owners(), 12: { buffer: this.model.memory.place }, 13: { buffer: this.model.memory.shape } }; }
  update(work: GPUComputePassEncoder): void {
    this.easel.gpu.queue.writeBuffer(this.easel.field, 24, new Uint32Array([this.model.count]));
    if (this.foggy) this.fog.update(work, this.whole); this.surface.update(work, this.model.count, this.whole); this.hollow.update(work); this.brew.update(work, this.model.count, this.whole);
  }
}
