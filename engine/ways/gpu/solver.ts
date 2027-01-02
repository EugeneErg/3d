import { read } from "../../device/read";
import { GONE, MIX } from "../../world/records";
import type { Drops, Hand, Puff, World } from "../../world/world";
import type { Flows, Crowd, Health, Way } from "../way";
import type { Play } from "../../world/scene";
import { audit, type Audit } from "./auditor";
import { Census } from "./census";
import { Memory } from "./memory";
import { parcel, ROWS } from "./parcel";
import { blows, passport } from "./passport";
import type { Pipes } from "./pipes";
import { Rhythm } from "./rhythm";
import type { Firm } from "./firm";
import { Strokes } from "./strokes";
import { differs, rubsOf, setsAlone, thickOf, unitsOf, type Units } from "./units";

/** Ведёт вещество частицами: из каких дел складывается шаг. Сами дела – strokes, как часто – rhythm, память, единицы и сверка – в своих файлах. */
export class Solver implements Way, Flows {
  readonly memory: Memory;
  /** Нужно ли вести газ по клеткам: только если ему есть отчего меняться и он не улетает в пустоту. */
  windy: boolean;
  /** Есть ли здесь такое тёплое и холодное, от которого само вещество меняется: что-то может застыть или растаять. */
  private turns: boolean;
  /** Есть ли здесь и масляное, и водное: им расходиться. */
  private readonly parts: boolean;
  count = 0;
  /** Которое по счёту состояние мира. Не сменилось – перерисовывать нечего. */
  edition = 0;
  /** Которое по счёту расположение вещества: меняется реже, у спящего мира едут только тепло и газ. */
  layout = 0;
  hand: Hand | null = null;
  /** Источники в воздухе на этот кадр. */
  private puffs: Puff[] = [];
  readonly hold = null;
  private readonly units: Units;
  /** Сколько вещества и тепла долили в сцену после начала. */
  private readonly given = new Array<number>(9).fill(0);
  /** Что считать в этом кадре и как часто; перепись, по которой это решается; сами дела. */
  private readonly rhythm: Rhythm; private readonly census: Census; private readonly strokes: Strokes;
  /** Тела, если они здесь бывают. */
  private readonly firm: Firm | null;
  /** За сколько секунд считается обмен. */
  private lapse = 0;
  private time = 0;

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly world: World & Pick<Play, "reach">, bodies?: (memory: Memory) => Firm) {
    this.units = unitsOf(world); this.rhythm = new Rhythm(world);
    this.windy = world.airy || world.outside > 0 && world.stove > 0 || differs(world, world.warmth); this.turns = setsAlone(world);
    this.memory = new Memory(gpu, pipes.layout, world, bodies !== undefined); this.census = new Census(gpu, this.memory); this.strokes = new Strokes(pipes, this.memory, world); this.firm = bodies?.(this.memory) ?? null;
    this.parts = world.kinds.some(m => m.oily);
    this.add({ drops: world.start(), warmth: world.warmth }); for (const d of world.puts) this.add(d); this.given.fill(0);
    this.tell(1 / 60 / this.rhythm.full);
  }

  get full(): boolean { return this.count >= this.world.capacity; }
  /** Есть ли в сцене тёплое и холодное. */
  get warm(): boolean { return this.windy || this.turns; }

  readonly flows = this;
  get bodily(): boolean { return this.firm !== null; }
  get sight() { return { grains: this }; }
  async crowd(): Promise<Crowd> { return { objects: 0, particles: this.count }; }

  put(): void { throw new Error("Здесь телам не место: сцена не сказала, что они бывают (yard)"); }

  async health(): Promise<Health> {
    const { gpu, memory, count } = this, place = new Float32Array(await read(gpu, memory.place)), h = { firm: 0, gone: 0, bad: 0, lost: 0 };
    for (let p = 0; p < count; p++) { const y = place[p * 4 + 1]!; if (Number.isNaN(y)) h.bad++; else if (y < GONE / 2) h.gone++; }
    return h;
  }
  /** Частиц десятки тысяч: такую запись не переслать. */
  async save(): Promise<null> { return null; }
  load(): never { throw new Error("Мир из частиц повторяют по записи действий"); }

  /** Добавляет вещество. Не поместится – войдёт сколько есть места. */
  add(more: Drops): void {
    const { world, gpu, memory } = this, n = Math.min(more.drops.length / 6, world.capacity - this.count);
    if (n <= 0) return;
    const p = parcel(more, n, world);
    if (differs(world, more.warmth)) this.windy = true; if (more.bulks && Math.abs(more.warmth - world.warmth) > 1) this.turns = true;
    gpu.queue.writeBuffer(memory.place, this.count * 16, p.place); gpu.queue.writeBuffer(memory.motion, this.count * ROWS * 4, p.motion); gpu.queue.writeBuffer(memory.mixes, this.count * MIX * 4, p.mixes);
    if (more.jet) memory.strand.add(this.count, n, more.jet);
    let fast = 0; for (let q = 0; q < n; q++) fast = Math.max(fast, Math.hypot(more.drops[q * 6 + 3]!, more.drops[q * 6 + 4]!, more.drops[q * 6 + 5]!));
    this.rhythm.wake(); this.census.joined(more.bulks ? 0 : n, fast, more.bulks ? 0 : thickOf(world, more.made, more.warmth)); this.count += n; this.edition++; this.layout++; p.holds.forEach((v, k) => { this.given[k]! += v; });
  }

  breathe(puff: Puff): void { this.puffs.push(puff); }

  /** Меняет воздух комнаты: дальше снаружи приходит уже такой. */
  air(warmth: number): void {
    const { world } = this; if (differs(world, warmth)) this.windy = true;
    world.outsideWarmth = warmth; this.turns ||= this.firm !== null && world.kinds.some((m, k) => world.pours[k]! > 0 && m.melts > warmth);
  }

  audit(): Promise<Audit> { this.tell(1 / 60 / this.rhythm.full); return audit(this.gpu, this.pipes, this.memory, this.units, this.count, this.given); }

  /** Записывает кусок мира длиной в part шестидесятых секунды, не больше одной. Шаг счёта от этого не растёт. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part = 1): void {
    const span = part / 60, crowd = Math.ceil(this.count / 64), { strokes, windy, firm } = this;
    if (this.hand || blows(this.world)) this.rhythm.wake();
    const { steps, flows, lapse, each, asleep: still } = this.rhythm.next(part, this.census.tally, this.warm), asleep = still && !firm; this.lapse = lapse; // спят ли тела, вода не знает
    this.tell(span / steps, span); const rubs = rubsOf(this.world, this.census.tally.thickest, span / steps);
    if (asleep && !lapse) return;
    this.edition++; if (!asleep) this.layout++;
    for (let s = 0; s < (asleep ? 1 : steps); s++) {
      const trades = each || (s === 0 && lapse > 0);
      strokes.begin(encoder);
      // Сетка нужна жидкости и обмену, а раз в кадр – картинке.
      if (flows || trades || s === 0) strokes.spread(crowd, firm);
      // Книга нужна и трению жидкости; где ничего не течёт – только обмену.
      if (flows || trades) strokes.exchange(crowd, trades, windy);
      if (flows) strokes.press(firm, rubs, windy);
      if (!asleep) { if (flows && this.parts) strokes.part(crowd); strokes.move(crowd); if (firm) strokes.carry(firm, flows); }
      if (windy && trades) strokes.blow();
      if (flows) strokes.loosen(crowd, firm);
      strokes.end();
    }
    this.puffs = []; this.census.take(encoder, pass => { pass.setPipeline(this.pipes.census); pass.setBindGroup(0, this.memory.tasks.census); pass.dispatchWorkgroups(crowd); });
  }

  free(): void { this.census.free(); this.memory.free(); }

  private tell(dt: number, span = 0): void {
    const { time, count, warm, hand, lapse } = this;
    this.gpu.queue.writeBuffer(this.memory.world, 0, passport(this.world, this.units, { dt, lapse, time, count, warm, hand, homes: this.memory.homes, bodies: this.firm !== null, puffs: this.puffs })); this.time += span;
  }
}
