import record from "../body/body.wgsl";
import solids from "./solids.wgsl";
import type { Shelf } from "./easel";
import type { Matter } from "./matter";
import type { Sight, Things } from "./model";

/** Мир из твёрдых тел: луч встречает саму форму, строить для него нечего. */
export class Solids implements Matter<Things> {
  readonly code = record + solids; readonly variants = [{}]; readonly variant = 0; readonly foggy = false;
  private model!: Things;
  get things(): number { return this.model.count; }
  show(_: Sight, model: Things): void { this.model = model; }
  ready(): void { /* всё уже в памяти тел */ }
  shelf(): Shelf { return { 2: { buffer: this.model.body }, 3: { buffer: this.model.shape } }; }
  own(): Shelf { return {}; }
  update(): void { /* тела рисуются как есть */ }
}
