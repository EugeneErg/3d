import grid from "./grid.wgsl";
import only from "./grid_only.wgsl";
import { Brew } from "./brew";
import { Fog } from "./fog";
import { Hollow } from "./hollow";
import { FINE, Surface } from "./surface";
import { Twine } from "./twine";
import type { Easel, Shelf } from "./easel";
import type { Matter } from "./matter";
import type { Grains } from "../ways/sight";
import type { Sight } from "./model";
import { densityOf } from "../world/world";

/** Мир из частиц: поверхность, туман и пустые места по клеткам. */
export class Grid implements Matter<Grains> {
  readonly part = grid; readonly code = this.part + only; readonly variants = [{}]; readonly variant = 0;
  private readonly surface: Surface; private readonly fog: Fog; private readonly hollow: Hollow; private readonly brew: Brew; private readonly twine: Twine; private readonly soft: GPUSampler;
  private model!: Grains; private whole: number[] = [];

  constructor(private readonly easel: Easel) {
    this.surface = new Surface(easel); this.fog = new Fog(easel); this.hollow = new Hollow(easel); this.brew = new Brew(easel); this.twine = new Twine(easel); this.soft = easel.gpu.createSampler({ magFilter: "linear", minFilter: "linear" });
  }
  get foggy(): boolean { return this.model.windy; }
  get brews(): boolean { return this.brew.many; }

  show(scene: Sight, model: Grains): void {
    this.model = model; this.whole = scene.cells.map(c => Math.ceil(c / 4)); const raw = new ArrayBuffer(32);
    new Uint32Array(raw).set(scene.cells); new Float32Array(raw).set([scene.size, scene.dust, densityOf(scene)], 3); new Uint32Array(raw).set([0, FINE], 6);
    this.easel.gpu.queue.writeBuffer(this.easel.field, 0, raw);
    this.twine.show(scene, model); this.surface.show(scene, model, this.twine.view()); this.fog.show(scene, model); this.hollow.show(scene, this.surface.coarse(), this.fog.view()); this.brew.show(scene, model, this.twine.nearest());
  }
  ready(): void { /* всё готово с show */ }
  shelf(): Shelf { const { surface, fog, hollow, brew, twine } = this; return { 2: surface.coarse(), 3: surface.exact(), 4: fog.view(), 23: fog.smog(), 24: fog.rug(), 5: this.soft, 14: hollow.view(), 18: brew.view(), 22: brew.murk(), 21: twine.view() }; }
  own(): Shelf { return {}; }
  update(work: GPUComputePassEncoder): void {
    this.easel.gpu.queue.writeBuffer(this.easel.field, 24, new Uint32Array([this.model.count]));
    if (this.foggy) this.fog.update(work, this.whole); this.twine.update(work, this.model.count, this.whole); this.surface.update(work, this.model.count, this.whole); this.hollow.update(work); this.brew.update(work, this.model.count, this.whole);
  }
}
