import { TALLY_BYTES } from "../census";
import type { Substance } from "../../../matter/substances";
import type { Yard } from "../../../world/yard";
import type { BodyPipes } from "./pipes";
import { EACH, FATE, HEAD, JOLT, KINDS, LINKS, PAIR, RECORD, SHAPE, TOUCH } from "./store";

/** Соседей у тела в среднем не больше. */
const NEAR = 32;
/** Паспорт двора, байт, и работы, которые считает сама видеокарта: пять по четыре числа, см. count.wgsl. */
const YARD_BYTES = 80, WORKS_BYTES = 80;

/** Память мира тел на видеокарте: полки, чем они заполнены вначале и какой программе какие нужны. О порядке счёта не знает. */
export class Shelves {
  /** Тела, их формы и обходы граней. */
  readonly body: GPUBuffer; readonly shape: GPUBuffer; readonly links: GPUBuffer; /** Каждое тело здесь само по себе: продолжений у граней нет, рисунок – от своей середины. */ readonly seams: GPUBuffer; readonly rests: GPUBuffer;
  /** Сколько кого в мире и толчки каждому телу, см. crowd.wgsl; паспорт двора; сколько пачек запускать; перепись. */
  readonly crowd: GPUBuffer; readonly yard: GPUBuffer; readonly works: GPUBuffer; readonly counted: GPUBuffer;
  /** Полки двух последних поисков касаний: новый начинает с того, что нашёл прошлый. */
  readonly touching: GPUBindGroup[]; readonly breaking: GPUBindGroup[]; readonly counting: GPUBindGroup[];
  /** Сколько мест для тел, вместе с осколками, и для пар соседей. */
  readonly slots: number; readonly pairs: number;
  private readonly owned: GPUBuffer[] = [];

  constructor(readonly gpu: GPUDevice, pipes: BodyPipes, { seats, shards }: Pick<Yard, "seats" | "shards">, kinds: Substance[]) {
    const { STORAGE, UNIFORM, INDIRECT, COPY_DST, COPY_SRC } = GPUBufferUsage, slots = this.slots = seats + shards, many = this.pairs = slots * NEAR;
    const make = (size: number, usage: number = STORAGE) => { const b = gpu.createBuffer({ size, usage: usage | COPY_DST | COPY_SRC }); this.owned.push(b); return b; }, two = (size: number) => [make(size), make(size)] as const;
    this.body = make(slots * RECORD * 4); this.shape = make(slots * SHAPE * 16); this.links = make(slots * LINKS * 4);
    this.seams = make(slots * SHAPE * 4); this.rests = make(slots * 16);
    this.crowd = make((HEAD + slots * JOLT) * 4); this.yard = make(YARD_BYTES, UNIFORM); this.works = make(WORKS_BYTES, STORAGE | INDIRECT); this.counted = make(TALLY_BYTES);
    const pairs = two(16 + many * PAIR * 4), touch = two(many * EACH * TOUCH * 4), stuff = make(KINDS * 32, UNIFORM), fate = make(slots * FATE * 4), suspect = make(slots * 4);
    gpu.queue.writeBuffer(this.crowd, 8, new Uint32Array([0, seats, slots]));
    gpu.queue.writeBuffer(stuff, 0, new Float32Array(kinds.slice(0, KINDS).flatMap(({ firm, packs }) => firm ? [firm.stiff / (1 - firm.thins ** 2), firm.tears, firm.dents, firm.cracks, firm.stiff, packs, firm.tires, 0] : new Array<number>(8).fill(0))));

    const group = (layout: GPUBindGroupLayout, on: Record<number, GPUBuffer>) => gpu.createBindGroup({ layout, entries: Object.entries(on).map(([binding, buffer]) => ({ binding: Number(binding), resource: { buffer } })) });
    const common = { 0: this.yard, 1: this.body, 2: this.shape, 3: this.links, 8: this.crowd, 9: stuff }, both = <T>(one: (now: 0 | 1, past: 0 | 1) => T) => [one(0, 1), one(1, 0)];
    this.touching = both((now, past) => group(pipes.touching, { ...common, 4: pairs[now], 5: pairs[past], 6: touch[now], 7: touch[past] }));
    this.breaking = both(now => group(pipes.breaking, { ...common, 4: pairs[now], 6: touch[now], 10: fate, 12: suspect }));
    this.counting = both(now => group(pipes.counting, { 0: this.yard, 4: pairs[now], 8: this.crowd, 11: this.works }));
  }

  /** Полки, которые помнят мир, и сколько байт в них у каждого тела. */
  get kept(): [GPUBuffer, number][] { return [[this.body, RECORD * 4], [this.shape, SHAPE * 16], [this.links, LINKS * 4]]; }

  free(): void { for (const b of this.owned) b.destroy(); }
}
