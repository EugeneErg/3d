import type { Grains, Model, Things } from "../ways/sight";
import both from "./both.wgsl";
import type { Shelf } from "./easel";
import type { Grid } from "./grid";
import type { Matter } from "./matter";
import type { Sight } from "./model";
import type { Solids } from "./solids";

/** Что показывает мир, где есть и вода, и тела. */
export interface Mixed extends Model { grains: Grains; things: Things }

/** Вода и тела вместе. Каждый готовит своё сам, здесь только порядок на пути луча. */
export class Both implements Matter<Mixed> {
  readonly code: string;
  constructor(private readonly grid: Grid, private readonly solids: Solids) { this.code = grid.part + solids.part + both; }
  get variants() { return this.grid.variants; }
  get variant(): number { return this.grid.variant; }
  get foggy(): boolean { return this.grid.foggy; }
  get brews(): boolean { return this.grid.brews; }
  show(scene: Sight, { grains, things }: Mixed): void { this.grid.show(scene, grains); this.solids.show(scene, things); }
  ready(): void { this.grid.ready(); this.solids.ready(); }
  shelf(): Shelf { return { ...this.grid.shelf(), ...this.solids.shelf() }; }
  own(): Shelf { return this.solids.own(); }
  update(work: GPUComputePassEncoder): void { this.grid.update(work); this.solids.update(work); }
}
