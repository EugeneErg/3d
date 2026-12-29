import type { World } from "../../../world/world";
import type { Thing } from "../../../world/yard";
import type { Way } from "../../way";
import { Census } from "../census";
import type { BodyPipes } from "./pipes";
import { pack, RECORD, sizesOf } from "./store";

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
const PAIR = 16, TOUCH = 64, EACH = 4, JOLT = 7;

/** Сколько места под форму заводить на тело: углов и граней, номеров на обход. У бруска 14 и 60, у осколка в среднем больше. */
const SHAPE = 32, LINKS = 128;
/** Соседей у тела в среднем не больше. */
const NEAR = 16;

/** Мир твёрдых тел: летят, падают, касаются. Частиц и клеток не знает. */
export class Bodies implements Way {
  /** Сколько тел всего и сколько из них могут двигаться. */
  count = 0; loose = 0; edition = 0; layout = 0;
  readonly body: GPUBuffer; readonly shape: GPUBuffer; readonly links: GPUBuffer;
  private readonly yard: GPUBuffer; private readonly jolt: GPUBuffer; private readonly pairs: GPUBuffer[]; private readonly touch: GPUBuffer[]; private readonly counted: GPUBuffer;
  private readonly shelves: GPUBindGroup[]; private readonly census: Census; private readonly owned: GPUBuffer[] = [];
  private used = { shape: 0, links: 0 }; private turn = 0; private calm = 0; private heard = 0; private least = Infinity; private tug = "";

  constructor(private readonly gpu: GPUDevice, private readonly pipes: BodyPipes, private readonly room: number, private readonly world: Pick<World, "gravity" | "pulls">) {
    const pairs = this.many = room * NEAR, make = (size: number, usage = GPUBufferUsage.STORAGE) => { const b = gpu.createBuffer({ size, usage: usage | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC }); this.owned.push(b); return b; };
    this.yard = make(64, GPUBufferUsage.UNIFORM); this.body = make(room * RECORD * 4); this.shape = make(room * SHAPE * 16); this.links = make(room * LINKS * 4); this.jolt = make((room + 1) * JOLT * 4); this.counted = make(8);
    this.pairs = [0, 1].map(() => make(16 + pairs * PAIR)); this.touch = [0, 1].map(() => make(pairs * EACH * TOUCH));
    this.shelves = [0, 1].map(k => gpu.createBindGroup({ layout: pipes.layout, entries: [this.yard, this.body, this.shape, this.links, this.pairs[k]!, this.pairs[1 - k]!, this.touch[k]!, this.touch[1 - k]!, this.jolt].map((buffer, binding) => ({ binding, resource: { buffer } })) }));
    this.census = new Census(gpu, { counted: this.counted });
  }
  private readonly many: number;
  get full(): boolean { return this.count >= this.room; }

  /** Ставит тело в мир. Нет места – не поместилось, и вернёт false. */
  add(thing: Thing): boolean {
    const { gpu, used, room } = this, need = sizesOf(thing.solid); if (this.full || used.shape + need.shape > room * SHAPE || used.links + need.links > room * LINKS) return false;
    const p = pack(thing, used.shape, used.links);
    gpu.queue.writeBuffer(this.body, this.count * RECORD * 4, p.record); gpu.queue.writeBuffer(this.shape, used.shape * 16, p.shape); if (p.links.length) gpu.queue.writeBuffer(this.links, used.links * 4, p.links);
    used.shape += need.shape; used.links += need.links; this.count++; this.edition++; this.layout++; this.calm = 0;
    if (!thing.fixed) { this.loose++; this.least = Math.min(this.least, thing.solid.reach); this.census.joined(0, Math.hypot(...(thing.speed ?? [0, 0, 0]))); }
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
    const raw = new ArrayBuffer(64); new Float32Array(raw).set([...gravity, dt, 0, dt * each, 0, pull, ...pulls.flatMap(p => [...p.at, p.strength])]); new Uint32Array(raw).set([this.count], 4); new Uint32Array(raw).set([this.many], 6); this.gpu.queue.writeBuffer(this.yard, 0, raw);
    const { pipes: p } = this, all = Math.ceil(this.count / 64), points = Math.ceil(this.many * EACH / 64);
    for (let look = 0; look < looks; look++) {
      this.turn = 1 - this.turn; encoder.clearBuffer(this.pairs[this.turn]!, 0, 16);
      const work = encoder.beginComputePass(); work.setBindGroup(0, this.shelves[this.turn]!); const run = (pipe: GPUComputePipeline, n: number) => { work.setPipeline(pipe); work.dispatchWorkgroups(n); };
      const agree = (task: number, rounds: number) => { for (let k = 0; k < rounds; k++) { run(p.bear[task]!, points); run(p.move[1]!, all); } };
      run(p.pairs, all); run(p.meet, Math.ceil(this.many / 16));
      for (let s = 0; s < each; s++) { run(p.move[0]!, all); agree(0, 1); agree(1, ROUNDS); run(p.move[2]!, all); agree(2, AFTER); }
      work.end();
    }
    encoder.clearBuffer(this.jolt, this.count * JOLT * 4, 4);
    this.census.take(encoder, pass => { pass.setBindGroup(0, this.shelves[this.turn]!); pass.setPipeline(p.move[3]!); pass.dispatchWorkgroups(all); }, () => encoder.copyBufferToBuffer(this.jolt, this.count * JOLT * 4, this.counted, 4, 4));
  }

  free(): void { this.census.free(); for (const b of this.owned) b.destroy(); }
}
