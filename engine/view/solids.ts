import { numbersIn } from "../math/shared";
import record from "../body/body.wgsl";
import type { Easel, Shelf } from "./easel";
import { run } from "./easel";
import type { Matter } from "./matter";
import type { Things } from "../ways/sight";
import type { Sight } from "./model";
import nest from "./nest.wgsl";
import nesting from "./nesting.wgsl";
import solids from "./solids.wgsl";
import only from "./solids_only.wgsl";

/** Полка клеток, байт: заголовки списков и записи по два числа, см. nest.wgsl. */
const of = numbersIn(nest), LISTS = 2 + of("WIDE") * of("HIGH") * of("DEEP"), NEST = (LISTS + (of("ENTRIES") + 1) * 2) * 4;

/** Мир из твёрдых тел: луч встречает саму форму. Строим только список, кто в какой клетке. */
export class Solids implements Matter<Things> {
  readonly part = record + nest + solids; readonly code = this.part + only; readonly variants = [{}]; readonly variant = 0; readonly foggy = false; readonly brews = false;
  private model!: Things; private readonly nest: GPUBuffer; private pipes: GPUComputePipeline[] | null = null; private shelves: GPUBindGroup[] = [];
  constructor(private readonly easel: Easel) { this.nest = easel.store(NEST); }
  show(_: Sight, model: Things): void { this.model = model; this.shelves = []; }
  ready(): void {
    const { easel } = this; if (!this.pipes) { const module = easel.sighted(record + nest + nesting); this.pipes = [0, 1].map(task => easel.count("клетки для луча", module, { task })); }
    if (!this.shelves.length) this.shelves = [easel.bind(this.pipes[0]!, { 0: { buffer: easel.eye }, ...this.list() }), easel.before(this.pipes[1]!, this.list())];
  }
  private list(): Shelf { return { 15: { buffer: this.model.body }, 16: { buffer: this.model.shape }, 17: { buffer: this.nest } }; }
  shelf(): Shelf { return { 15: { buffer: this.model.body }, 16: { buffer: this.model.shape }, 17: { buffer: this.nest }, 19: { buffer: this.model.seams } }; }
  own(): Shelf { return { 20: { buffer: this.model.rests } }; }
  update(work: GPUComputePassEncoder): void { run(work, this.pipes![0]!, this.shelves[0]!, Math.ceil(LISTS / 64)); run(work, this.pipes![1]!, this.shelves[1]!, Math.ceil(this.model.slots / 64)); }
}
