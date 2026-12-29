import type { World } from "../../../world/world";
import { read } from "../../../device/read";
import type { Vec3 } from "../../../math/vector";
import { tossed, type Throw } from "../../../world/acts";
import type { Play } from "../../../world/scene";
import type { Thing, Yard } from "../../../world/yard";
import type { Health, Way } from "../../way";
import { Census } from "../census";
import type { BodyPipes } from "./pipes";
import { EACH, FATE, HEAD, JOLT, KINDS, LINKS, pack, PAIR, RECORD, SHAPE, sizesOf, TOUCH } from "./store";

/** Мелких шагов в кадре: столько нужно, чтобы груда улеглась (ways.md: при пяти не успокаивались шесть груд из шестнадцати, при двенадцати – ни одна). */
const STEPS = 12;
/** Сколько раз за шаг тела договариваются о толчках все вместе, сколько напоследок – только с неподвижным (Catto, 2024: последнее слово за тем, кто не уступит) и сколько потом, без возврата захода. */
const ROUNDS = 12, LAST = 4, AFTER = 4;
/** За один поиск касаний самое быстрое не должно уехать дальше этой доли самого маленького тела. */
const HOP = 0.5;
/** Столько ответов подряд всё стоит – мир уснул; медленнее стольких м/с – стоит. */
const DOZE = 10, STILL = 0.002;
/** За один поиск касаний тело делится пополам не больше стольких раз подряд: из одного – до 256 кусков. */
const SPLITS = 8;
/** Соседей у тела в среднем не больше. */
const NEAR = 32;

/** Где в записи тела обращённая масса и живо ли оно, см. body/body.wgsl. */
const LIGHT = 3, ALIVE = 31, NAMES = 24;
/** Какие знаки дробного числа оставить в копии сцены. */
const ROUGH = 0xffffff80;
/** Мир твёрдых тел: летят, падают, касаются, раскалываются. Частиц и клеток не знает. */
export class Bodies implements Way {
  /** Сколько тел поставлено страницей. */
  count = 0; edition = 0; layout = 0;
  readonly body: GPUBuffer; readonly shape: GPUBuffer; private readonly crowdShelf: GPUBuffer;
  /** Сколько мест на полках тел: свои и для осколков. Пустые места помечены alive = 0. */
  readonly slots: number;
  private readonly links: GPUBuffer; private readonly yard: GPUBuffer; private readonly pairs: GPUBuffer[]; private readonly works: GPUBuffer; private readonly counted: GPUBuffer; private readonly many: number;
  private readonly touching: GPUBindGroup[]; private readonly breaking: GPUBindGroup[]; private readonly counting: GPUBindGroup[]; private readonly census: Census; private readonly owned: GPUBuffer[] = [];
  private readonly seats: number; private readonly crumb: number; private moving = 0; private turn = 0; private calm = 0; private heard = 0; private least = Infinity; private tug = "";

  constructor(private readonly gpu: GPUDevice, private readonly pipes: BodyPipes, { seats, shards, crumb }: Pick<Yard, "seats" | "shards" | "crumb">, private readonly world: Pick<World, "gravity" | "pulls" | "kinds" | "size"> & Pick<Play, "reach">) {
    this.seats = seats; this.crumb = crumb; const room = this.slots = seats + shards, many = this.many = room * NEAR, { STORAGE, UNIFORM, INDIRECT, COPY_DST, COPY_SRC } = GPUBufferUsage;
    const make = (size: number, usage: number = STORAGE) => { const b = gpu.createBuffer({ size, usage: usage | COPY_DST | COPY_SRC }); this.owned.push(b); return b; };
    this.yard = make(80, UNIFORM); this.body = make(room * RECORD * 4); this.shape = make(room * SHAPE * 16); this.links = make(room * LINKS * 4); this.crowdShelf = make((HEAD + room * JOLT) * 4); this.works = make(80, STORAGE | INDIRECT); this.counted = make(8);
    this.pairs = [0, 1].map(() => make(16 + many * PAIR * 4)); const touch = [0, 1].map(() => make(many * EACH * TOUCH * 4)), stuff = make(KINDS * 32, UNIFORM), fate = make(room * FATE * 4), suspect = make(room * 4), { pairs } = this;
    gpu.queue.writeBuffer(this.crowdShelf, 8, new Uint32Array([0, seats, room])); gpu.queue.writeBuffer(stuff, 0, new Float32Array(world.kinds.slice(0, KINDS).flatMap(({ firm, packs }) => firm ? [firm.stiff / (1 - firm.thins ** 2), firm.tears, firm.dents, firm.cracks, firm.stiff, packs, firm.tires, 0] : new Array<number>(8).fill(0))));
    const group = (layout: GPUBindGroupLayout, on: Record<number, GPUBuffer>) => gpu.createBindGroup({ layout, entries: Object.entries(on).map(([binding, buffer]) => ({ binding: Number(binding), resource: { buffer } })) });
    const common = { 0: this.yard, 1: this.body, 2: this.shape, 3: this.links, 8: this.crowdShelf, 9: stuff };
    this.touching = [0, 1].map(k => group(pipes.touching, { ...common, 4: pairs[k]!, 5: pairs[1 - k]!, 6: touch[k]!, 7: touch[1 - k]! })); this.breaking = [0, 1].map(k => group(pipes.breaking, { ...common, 4: pairs[k]!, 6: touch[k]!, 10: fate, 12: suspect })); this.counting = [0, 1].map(k => group(pipes.counting, { 0: this.yard, 4: pairs[k]!, 8: this.crowdShelf, 11: this.works }));
    this.census = new Census(gpu, { counted: this.counted });
  }
  get full(): boolean { return this.count >= this.seats; }
  /** Сколько тел может двигаться, вместе с осколками. Об осколках видеокарта рассказывает с опозданием на кадр-другой. */
  get crowd() { return { many: this.moving + this.census.tally.flowing, name: "тел" }; }
  get sight() { return { things: this }; }

  toss(tool: Throw, eye: Vec3, to: Vec3): void { this.add(tossed(tool, this.world, eye, to)); }

  async health(): Promise<Health> {
    const f = new Float32Array(await read(this.gpu, this.body)), u = new Uint32Array(f.buffer), h = { firm: 0, gone: 0, bad: 0, lost: Math.max(0, new Uint32Array(await read(this.gpu, this.crowdShelf, HEAD * 4))[9]! - this.many) };
    for (let k = 0; k < this.slots; k++) { const o = k * RECORD, y = f[o + 1]!; if (!u[o + ALIVE]) { if (k < this.count) h.gone++; } else if (Number.isNaN(y)) h.bad++; else if (f[o + LIGHT]) h.firm++; }
    return h;
  }
  /** Все занятые места подряд: номер, запись, форма, обходы. Впереди – начало crowd. */
  async save(): Promise<Uint8Array<ArrayBuffer>> {
    const { gpu } = this, [head, ...shelves] = await Promise.all([read(gpu, this.crowdShelf, HEAD * 4), ...this.kept.map(([b]) => read(gpu, b))]), parts: Uint8Array[] = [new Uint8Array(head!)], live = new Uint32Array(shelves[0]!);
    // Младшие знаки не нужны, а сжиматься мешают: оставляем пять верных цифр. Номера в записи тела не трогаем.
    for (let i = 0; i < live.length; i++) if (i % RECORD < NAMES) live[i]! &= ROUGH; const form = new Uint32Array(shelves[1]!); for (let i = 0; i < form.length; i++) form[i]! &= ROUGH;
    for (let k = 0; k < this.slots; k++) if (live[k * RECORD + ALIVE]) { parts.push(new Uint8Array(new Uint32Array([k]).buffer)); this.kept.forEach(([, wide], n) => { parts.push(new Uint8Array(shelves[n]!, k * wide, wide)); }); }
    const all = new Uint8Array(parts.reduce((n, p) => n + p.length, 0)); let at = 0; for (const p of parts) { all.set(p, at); at += p.length; } return all;
  }
  load(state: Uint8Array): void {
    const { queue } = this.gpu, raw = state.slice().buffer, one = 4 + this.kept.reduce((n, [, wide]) => n + wide, 0); queue.writeBuffer(this.crowdShelf, 0, raw, 0, HEAD * 4); this.count = new Uint32Array(raw, 0, HEAD)[2]!; this.moving = 0;
    queue.writeBuffer(this.body, 0, new Uint8Array(this.body.size));
    for (let at = HEAD * 4; at < raw.byteLength; at += one) { const k = new Uint32Array(raw, at, 1)[0]!; let from = at + 4; for (const [b, wide] of this.kept) { queue.writeBuffer(b, k * wide, raw, from, wide); from += wide; } if (k < this.count && new Float32Array(raw, at + 4, RECORD)[LIGHT]) this.moving++; }
    this.edition++; this.layout++; this.calm = 0; this.census.joined(0, 0);
  }
  /** Полки, которые помнят мир, и сколько байт в них у каждого тела. */
  private get kept(): [GPUBuffer, number][] { return [[this.body, RECORD * 4], [this.shape, SHAPE * 16], [this.links, LINKS * 4]]; }

  /** Ставит тело в мир. Нет места – не поместилось, и вернёт false. */
  add(thing: Thing): boolean {
    const { gpu, count: k } = this, need = sizesOf(thing.solid); if (this.full) return false;
    if (need.shape > SHAPE || need.links > LINKS) throw new Error("форма слишком сложная для одного тела"); if (!this.world.kinds[thing.kind]?.firm) throw new Error("у вещества нет чисел прочности, тело из него не сделать");
    const p = pack(thing, this.world.kinds[thing.kind]!, k * SHAPE, k * LINKS); this.count++;
    gpu.queue.writeBuffer(this.body, k * RECORD * 4, p.record); gpu.queue.writeBuffer(this.shape, k * SHAPE * 16, p.shape); if (p.links.length) gpu.queue.writeBuffer(this.links, k * LINKS * 4, p.links); gpu.queue.writeBuffer(this.crowdShelf, 8, new Uint32Array([this.count]));
    this.edition++; this.layout++; this.calm = 0;
    if (!thing.fixed) { this.moving++; this.least = Math.min(this.least, thing.solid.reach); this.census.joined(0, Math.hypot(...(thing.speed ?? [0, 0, 0]))); }
    return true;
  }

  /** Записывает кусок мира длиной в part шестидесятых секунды. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part = 1): void {
    const tally = this.census.tally, span = part / 60, { gravity, pulls } = this.world, tug = [...gravity, ...pulls.flatMap(p => [...p.at, p.strength, p.radius])].join();
    // Поменяли тяжесть – всё просыпается.
    if (tug !== this.tug) { this.tug = tug; this.calm = 0; }
    const pull = Math.hypot(...gravity) + pulls.reduce((s, p) => s + p.strength / p.radius ** 2, 0);
    if (tally.fastest > STILL) this.calm = 0; else if (tally.asked > this.heard) this.calm++; this.heard = tally.asked;
    if (this.calm > DOZE || !this.count) return;
    this.edition++; this.layout++;
    // Пока ответ шёл, всё могло разогнаться, но не быстрее, чем падая.
    const fast = tally.fastest + pull * (tally.age + 1) / 60, steps = Math.max(1, Math.ceil(STEPS * part)), looks = Math.min(steps, Math.max(1, Math.ceil(fast * span / (HOP * this.least)))), each = Math.ceil(steps / looks), dt = span / (each * looks);
    const raw = new ArrayBuffer(80); new Float32Array(raw).set([...gravity, dt, 0, dt * (each + 1), 0, pull, ...pulls.flatMap(p => [...p.at, p.strength])]); new Float32Array(raw).set(pulls.map(p => p.radius), 16); new Float32Array(raw).set([this.crumb ** 3], 4); new Uint32Array(raw).set([this.many], 6); this.gpu.queue.writeBuffer(this.yard, 0, raw);
    const { pipes: p } = this, all = Math.ceil(this.slots / 64), TOUCHES = 16, STRAIN = 32, SPLIT = 48, PAIRS = 64;
    for (let look = 0; look < looks; look++) {
      const now = this.turn = 1 - this.turn, work = encoder.beginComputePass(), on = (group: GPUBindGroup) => work.setBindGroup(0, group), run = (pipe: GPUComputePipeline, n: number) => { work.setPipeline(pipe); work.dispatchWorkgroups(n); }, due = (pipe: GPUComputePipeline, from: number) => { work.setPipeline(pipe); work.dispatchWorkgroupsIndirect(this.works, from); };
      const count = (task: number) => { on(this.counting[now]!); run(p.count[task]!, 1); }, find = (again: number) => { count(again); on(this.touching[now]!); run(p.pairs[again]!, all); count(2 + again); on(this.touching[now]!); due(p.meet[again]!, TOUCHES); };
      const agree = (task: number, rounds: number) => { for (let k = 0; k < rounds; k++) { due(p.bear[task]!, 0); run(p.move[1]!, all); } };
      // Кто не выдержит, ломается до того, как решатель его остановит; касания осколков ищем сразу же.
      const weigh = (sift: () => void) => { on(this.breaking[now]!); sift(); count(4); on(this.breaking[now]!); due(p.strain, STRAIN); count(5); on(this.breaking[now]!); for (let k = 0; k < SPLITS; k++) due(p.split, SPLIT); find(1); };
      find(0); weigh(() => run(p.sift, all));
      for (let s = 0; s < each; s++) {
        // Уехал кто-то дальше, чем для него искали, – ищем заново. Обычно работы здесь нет: решает видеокарта.
        if (s) { count(6); on(this.touching[now]!); due(p.pairs[2]!, PAIRS); count(7); on(this.touching[now]!); due(p.meet[2]!, TOUCHES); weigh(() => due(p.sift, PAIRS)); }
        run(p.move[0]!, all); agree(0, 1); agree(1, ROUNDS); agree(3, LAST); run(p.move[2]!, all); agree(2, AFTER);
      }
      work.end();
    }
    encoder.clearBuffer(this.crowdShelf, 4, 4);
    this.census.take(encoder, pass => { pass.setBindGroup(0, this.touching[this.turn]!); pass.setPipeline(p.move[3]!); pass.dispatchWorkgroups(all); }, () => encoder.copyBufferToBuffer(this.crowdShelf, 0, this.counted, 0, 8));
  }

  free(): void { this.census.free(); for (const b of this.owned) b.destroy(); }
}
