import type { World } from "../../../world/world";
import type { Thing } from "../../../world/yard";
import type { Way } from "../../way";
import { Census } from "../census";
import type { BodyPipes } from "./pipes";
import { LINKS, pack, RECORD, SHAPE, sizesOf } from "./store";

/** Мелких шагов в кадре: столько нужно, чтобы груда улеглась (ways.md: при пяти не успокаивались шесть груд из шестнадцати, при двенадцати – ни одна). */
const STEPS = 12;
/** Сколько раз за шаг тела договариваются о толчках и сколько – потом, без возврата захода. */
const ROUNDS = 16, AFTER = 4;
/** За один поиск касаний самое быстрое не должно уехать дальше этой доли самого маленького тела. */
const HOP = 0.5;
/** Столько ответов подряд всё стоит – мир уснул; медленнее стольких м/с – стоит. */
const DOZE = 10, STILL = 0.002;
/** Ближе этого, м, тело к притягивающей точке не подходит: она спрятана внутри него. */
const SOFT = 0.3;
const PAIR = 16, TOUCH = 80, EACH = 4, JOLT = 8;

/** За один поиск касаний тело делится пополам не больше стольких раз подряд: из одного – до 256 кусков. */
const SPLITS = 8;
/** Начало полки crowd, байт: осколков, самое быстрое в мм/с, сколько мест занято страницей, сколько всего у неё, сколько всего. */
const HEAD = 32;
/** Веществ не больше: столько строк в stuff. */
const KINDS = 8;
/** Соседей у тела в среднем не больше. */
const NEAR = 16;

/** Мир твёрдых тел: летят, падают, касаются, раскалываются. Частиц и клеток не знает. */
export class Bodies implements Way {
  /** Сколько тел поставлено страницей. */
  count = 0; edition = 0; layout = 0;
  readonly body: GPUBuffer; readonly shape: GPUBuffer; private readonly crowd: GPUBuffer;
  /** Сколько мест на полках тел: свои и для осколков. Пустые места помечены alive = 0. */
  readonly slots: number;
  private readonly links: GPUBuffer; private readonly yard: GPUBuffer; private readonly pairs: GPUBuffer[]; private readonly works: GPUBuffer; private readonly counted: GPUBuffer; private readonly many: number;
  private readonly touching: GPUBindGroup[]; private readonly breaking: GPUBindGroup[]; private readonly counting: GPUBindGroup[]; private readonly census: Census; private readonly owned: GPUBuffer[] = [];
  private moving = 0; private turn = 0; private calm = 0; private heard = 0; private least = Infinity; private tug = "";

  /** seats – сколько тел поставит страница, shards – на сколько осколков завести место, crumb – мельче куба с такой стороной, м, осколков не отделяем. */
  constructor(private readonly gpu: GPUDevice, private readonly pipes: BodyPipes, private readonly seats: number, shards: number, private readonly crumb: number, private readonly world: Pick<World, "gravity" | "pulls" | "kinds">) {
    const room = this.slots = seats + shards, many = this.many = room * NEAR, { STORAGE, UNIFORM, INDIRECT, COPY_DST, COPY_SRC } = GPUBufferUsage;
    const make = (size: number, usage: number = STORAGE) => { const b = gpu.createBuffer({ size, usage: usage | COPY_DST | COPY_SRC }); this.owned.push(b); return b; };
    this.yard = make(64, UNIFORM); this.body = make(room * RECORD * 4); this.shape = make(room * SHAPE * 16); this.links = make(room * LINKS * 4); this.crowd = make(HEAD + room * JOLT * 4); this.works = make(64, STORAGE | INDIRECT); this.counted = make(8);
    this.pairs = [0, 1].map(() => make(16 + many * PAIR)); const touch = [0, 1].map(() => make(many * EACH * TOUCH)), stuff = make(KINDS * 32, UNIFORM), fate = make(room * 32), suspect = make(room * 4), { pairs } = this;
    gpu.queue.writeBuffer(this.crowd, 8, new Uint32Array([0, seats, room])); gpu.queue.writeBuffer(stuff, 0, new Float32Array(world.kinds.slice(0, KINDS).flatMap(({ firm, packs }) => firm ? [firm.stiff / (1 - firm.thins ** 2), firm.tears, firm.dents, firm.cracks, firm.stiff, packs, 0, 0] : new Array<number>(8).fill(0))));
    const group = (layout: GPUBindGroupLayout, on: Record<number, GPUBuffer>) => gpu.createBindGroup({ layout, entries: Object.entries(on).map(([binding, buffer]) => ({ binding: Number(binding), resource: { buffer } })) });
    const common = { 0: this.yard, 1: this.body, 2: this.shape, 3: this.links, 8: this.crowd, 9: stuff };
    this.touching = [0, 1].map(k => group(pipes.touching, { ...common, 4: pairs[k]!, 5: pairs[1 - k]!, 6: touch[k]!, 7: touch[1 - k]! })); this.breaking = [0, 1].map(k => group(pipes.breaking, { ...common, 4: pairs[k]!, 6: touch[k]!, 10: fate, 12: suspect })); this.counting = [0, 1].map(k => group(pipes.counting, { 0: this.yard, 4: pairs[k]!, 8: this.crowd, 11: this.works }));
    this.census = new Census(gpu, { counted: this.counted });
  }
  get full(): boolean { return this.count >= this.seats; }
  /** Сколько тел может двигаться, вместе с осколками. Об осколках видеокарта рассказывает с опозданием на кадр-другой. */
  get loose(): number { return this.moving + this.census.tally.flowing; }

  /** Ставит тело в мир. Нет места – не поместилось, и вернёт false. */
  add(thing: Thing): boolean {
    const { gpu, count: k } = this, need = sizesOf(thing.solid); if (this.full) return false;
    if (need.shape > SHAPE || need.links > LINKS) throw new Error("форма слишком сложная для одного тела"); if (!this.world.kinds[thing.kind]?.firm) throw new Error("у вещества нет чисел прочности, тело из него не сделать");
    const p = pack(thing, k * SHAPE, k * LINKS); this.count++;
    gpu.queue.writeBuffer(this.body, k * RECORD * 4, p.record); gpu.queue.writeBuffer(this.shape, k * SHAPE * 16, p.shape); if (p.links.length) gpu.queue.writeBuffer(this.links, k * LINKS * 4, p.links); gpu.queue.writeBuffer(this.crowd, 8, new Uint32Array([this.count]));
    this.edition++; this.layout++; this.calm = 0;
    if (!thing.fixed) { this.moving++; this.least = Math.min(this.least, thing.solid.reach); this.census.joined(0, Math.hypot(...(thing.speed ?? [0, 0, 0]))); }
    return true;
  }

  /** Записывает кусок мира длиной в part шестидесятых секунды. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part = 1): void {
    const tally = this.census.tally, span = part / 60, { gravity, pulls } = this.world, tug = [...gravity, ...pulls.flatMap(p => [...p.at, p.strength])].join();
    // Поменяли тяжесть – всё просыпается.
    if (tug !== this.tug) { this.tug = tug; this.calm = 0; }
    const pull = Math.hypot(...gravity) + pulls.reduce((s, p) => s + p.strength / SOFT ** 2, 0);
    if (tally.fastest > STILL) this.calm = 0; else if (tally.asked > this.heard) this.calm++; this.heard = tally.asked;
    if (this.calm > DOZE || !this.count) return;
    this.edition++; this.layout++;
    // Пока ответ шёл, всё могло разогнаться, но не быстрее, чем падая.
    const fast = tally.fastest + pull * (tally.age + 1) / 60, steps = Math.max(1, Math.ceil(STEPS * part)), looks = Math.min(steps, Math.max(1, Math.ceil(fast * span / (HOP * this.least)))), each = Math.ceil(steps / looks), dt = span / (each * looks);
    const raw = new ArrayBuffer(64); new Float32Array(raw).set([...gravity, dt, 0, dt * each, 0, pull, ...pulls.flatMap(p => [...p.at, p.strength])]); new Float32Array(raw).set([this.crumb ** 3], 4); new Uint32Array(raw).set([this.many], 6); this.gpu.queue.writeBuffer(this.yard, 0, raw);
    const { pipes: p } = this, all = Math.ceil(this.slots / 64), STRAIN = 32, SPLIT = 48;
    for (let look = 0; look < looks; look++) {
      const now = this.turn = 1 - this.turn, work = encoder.beginComputePass(), on = (group: GPUBindGroup) => work.setBindGroup(0, group), run = (pipe: GPUComputePipeline, n: number) => { work.setPipeline(pipe); work.dispatchWorkgroups(n); }, due = (pipe: GPUComputePipeline, from: number) => { work.setPipeline(pipe); work.dispatchWorkgroupsIndirect(this.works, from); };
      const count = (task: number) => { on(this.counting[now]!); run(p.count[task]!, 1); }, find = (again: number) => { count(again); on(this.touching[now]!); run(p.pairs[again]!, all); count(2 + again); on(this.touching[now]!); due(p.meet[again]!, 16); };
      const agree = (task: number, rounds: number) => { for (let k = 0; k < rounds; k++) { due(p.bear[task]!, 0); run(p.move[1]!, all); } };
      find(0); on(this.breaking[now]!); run(p.sift, all); count(4); on(this.breaking[now]!); due(p.strain, STRAIN); count(5); on(this.breaking[now]!); for (let k = 0; k < SPLITS; k++) due(p.split, SPLIT); find(1);
      for (let s = 0; s < each; s++) { run(p.move[0]!, all); agree(0, 1); agree(1, ROUNDS); run(p.move[2]!, all); agree(2, AFTER); }
      work.end();
    }
    encoder.clearBuffer(this.crowd, 4, 4);
    this.census.take(encoder, pass => { pass.setBindGroup(0, this.touching[this.turn]!); pass.setPipeline(p.move[3]!); pass.dispatchWorkgroups(all); }, () => encoder.copyBufferToBuffer(this.crowd, 0, this.counted, 0, 8));
  }

  free(): void { this.census.free(); for (const b of this.owned) b.destroy(); }
}
