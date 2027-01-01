import { read } from "../../device/read";
import { BODIES, FACET, FORM, GONE, MIX } from "../../world/records";
import { thrown, type Throw } from "../../world/acts";
import type { Drops, Grip, Hand, World } from "../../world/world";
import type { Flows, Crowd, Health, Way } from "../way";
import type { Play } from "../../world/scene";
import type { Vec3 } from "../../math/vector";
import { audit, type Audit } from "./auditor";
import { Census } from "./census";
import { Memory } from "./memory";
import { parcel, ROWS } from "./parcel";
import { passport } from "./passport";
import type { Firm } from "./firm";
import { Pieces } from "./pieces";
import type { Pipes } from "./pipes";
import { Rhythm } from "./rhythm";
import { Strokes } from "./strokes";
import { differs, rubsOf, setsAlone, thickOf, unitsOf, type Units } from "./units";

/** Как быстро держатель ведёт кусок, м/с. */
const ARM = 0.15;

/** Ведёт мир во времени: из каких дел складывается шаг. Сами дела – strokes, как часто – rhythm, память, единицы и сверка – в своих файлах. */
export class Solver implements Way, Flows {
  readonly memory: Memory;
  /** Нужно ли вести газ по клеткам: только если ему есть отчего меняться и он не улетает в пустоту. */
  windy: boolean;
  /** Может ли здесь что-нибудь застыть. Если нет – куски не ищем. */
  freezes: boolean;
  count = 0;
  /** Которое по счёту состояние мира. Не сменилось – перерисовывать нечего. */
  edition = 0;
  /** Которое по счёту расположение вещества: меняется реже, у спящего мира едут только тепло и газ. */
  layout = 0;
  hand: Hand | null = null;
  /** Держатель: какую частицу и куда ведёт. С ней едет весь её кусок. */
  hold: Grip | null = null;
  private readonly units: Units;
  /** Сколько вещества и тепла долили в сцену после начала. */
  private readonly given = new Array<number>(9).fill(0);
  /** Что считать в этом кадре и как часто; перепись, по которой это решается; сами дела. */
  private readonly rhythm: Rhythm; private readonly census: Census; private readonly strokes: Strokes;
  /** Кто здесь держит форму: гости, которые живут в воде сами, или свои куски из частиц. */
  private readonly guests: Firm | null; private readonly pieces: Pieces;
  /** За сколько секунд считается обмен. */
  private lapse = 0;
  /** Номер следующего положенного куска. Больше любого номера в таблице: там их раздают заново каждый шаг. */
  private kin = BODIES + 1;
  private time = 0;

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly world: World & Pick<Play, "reach">, guests: (memory: Memory) => Firm | null = () => null) {
    this.units = unitsOf(world); this.rhythm = new Rhythm(world);
    this.windy = world.outside > 0 && world.stove > 0 || differs(world, world.warmth); this.freezes = setsAlone(world);
    this.memory = new Memory(gpu, pipes.layout, world, this.stiff); this.census = new Census(gpu, this.memory); this.strokes = new Strokes(pipes, this.memory, world); this.guests = guests(this.memory); this.pieces = new Pieces(pipes.clumps, this.memory, world.cells, () => Math.ceil(this.count / 64));
    this.add({ drops: world.start(), warmth: world.warmth }); for (const d of world.puts) this.add(d); this.given.fill(0);
    if (world.grip) this.hold = { ...world.grip };
    this.tell(1 / 60 / this.rhythm.full);
  }

  get full(): boolean { return this.count >= this.world.capacity; }
  /** Есть ли в сцене тёплое и холодное. */
  get warm(): boolean { return this.windy || this.freezes; }
  private get firm(): Firm | null { return this.guests ?? (this.freezes ? this.pieces : null); }
  /** Есть ли здесь частицы, что держат форму. */
  private get stiff(): boolean { return this.freezes || this.world.lumps.length > 0; }

  readonly flows = this;
  get firmly(): boolean { return this.firm !== null; }
  get sight() { return { grains: this }; }
  /** Гостей считает их хозяин, здесь – только куски из самих частиц. */
  async crowd(): Promise<Crowd> { return { objects: this.freezes && !this.guests ? await this.pieces.many(this.gpu) : 0, particles: this.count }; }

  toss(tool: Throw, eye: Vec3, to: Vec3): void { this.add(thrown(tool, this.world, eye, to)); }

  async health(): Promise<Health> {
    const { gpu, memory, count } = this, place = new Float32Array(await read(gpu, memory.place)), mixes = new Float32Array(await read(gpu, memory.mixes)), h = { firm: 0, gone: 0, bad: 0, lost: 0 };
    for (let p = 0; p < count; p++) { const y = place[p * 4 + 1]!; if (Number.isNaN(y)) h.bad++; else if (y < GONE / 2) h.gone++; else if (mixes[p * MIX + FORM]! > 0) h.firm++; }
    return h;
  }
  /** Частиц десятки тысяч: такую запись не переслать. */
  async save(): Promise<null> { return null; }
  load(): never { throw new Error("Мир из частиц повторяют по записи действий"); }

  /** Добавляет вещество. Не поместится – войдёт сколько есть места. */
  add(more: Drops): void {
    const { world, gpu, memory } = this, n = Math.min(more.drops.length / 6, world.capacity - this.count);
    if (n <= 0) return;
    const p = parcel(more, n, world, this.kin);
    if (p.facets) {
      if (!this.stiff) throw new Error("Сцена не предупредила, что в ней будут куски (lumps)");
      this.kin++; this.freezes = true; gpu.queue.writeBuffer(memory.shape, this.count * FACET * 16, p.facets);
    }
    if (differs(world, more.warmth)) this.windy = true;
    gpu.queue.writeBuffer(memory.place, this.count * 16, p.place); gpu.queue.writeBuffer(memory.motion, this.count * ROWS * 4, p.motion); gpu.queue.writeBuffer(memory.mixes, this.count * MIX * 4, p.mixes);
    let fast = 0; for (let q = 0; q < n; q++) fast = Math.max(fast, Math.hypot(more.drops[q * 6 + 3]!, more.drops[q * 6 + 4]!, more.drops[q * 6 + 5]!));
    this.rhythm.wake(); this.census.joined(p.firm ? 0 : n, fast, p.firm ? 0 : thickOf(world, more.made, more.warmth)); this.count += n; this.edition++; this.layout++; p.holds.forEach((v, k) => { this.given[k]! += v; });
  }

  /** Меняет воздух комнаты: дальше снаружи приходит уже такой. */
  air(warmth: number): void {
    const { world } = this; if (differs(world, warmth)) this.windy = true;
    world.outsideWarmth = warmth; this.freezes ||= this.stiff && world.kinds.some((m, k) => world.pours[k]! > 0 && m.melts > warmth);
  }

  audit(): Promise<Audit> { return audit(this.gpu, this.pipes, this.memory, this.units, this.count, this.given); }

  /** Записывает кусок мира длиной в part шестидесятых секунды, не больше одной. Шаг счёта от этого не растёт. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part = 1): void {
    const span = part / 60, crowd = Math.ceil(this.count / 64), { strokes, windy, firm } = this;
    if (this.hold) {
      const { at, to } = this.hold, way = to.map((v, a) => v - at[a]!), step = Math.min(1, ARM * span / Math.max(Math.hypot(...way), 1e-9));
      this.hold.at = at.map((v, a) => v + way[a]! * step) as Vec3;
    }
    if (this.hand || this.hold) this.rhythm.wake();
    const { steps, flows, lapse, each, asleep: still } = this.rhythm.next(part, this.census.tally, this.warm), asleep = still && !this.guests; this.lapse = lapse; // спят ли гости, вода не знает
    this.tell(span / steps, span); const rubs = rubsOf(this.world, this.census.tally.thickest, span / steps);
    if (asleep && !lapse) return;
    firm?.begin?.(part, steps);
    this.edition++; if (!asleep) this.layout++;
    for (let s = 0; s < (asleep ? 1 : steps); s++) {
      const trades = each || (s === 0 && lapse > 0);
      strokes.begin(encoder);
      // Сетка нужна жидкости и обмену, а раз в кадр – картинке.
      if (flows || trades || s === 0) strokes.spread(crowd, firm);
      // Книга нужна и трению жидкости; где ничего не течёт – только обмену.
      if (flows || trades) strokes.exchange(crowd, trades, windy);
      if (flows) strokes.press(firm, rubs);
      if (!asleep) { strokes.move(crowd, flows); if (firm) strokes.carry(firm, flows); }
      if (windy && trades) strokes.blow();
      if (flows) strokes.loosen(crowd, firm);
      strokes.end();
    }
    this.census.take(encoder, pass => { pass.setPipeline(this.pipes.census); pass.setBindGroup(0, this.memory.tasks.census); pass.dispatchWorkgroups(crowd); });
  }

  free(): void { this.census.free(); this.memory.free(); }

  private tell(dt: number, span = 0): void {
    const { time, count, warm, hand, hold, lapse } = this;
    this.gpu.queue.writeBuffer(this.memory.world, 0, passport(this.world, this.units, { dt, lapse, time, count, warm, hand, hold, homes: this.memory.homes, firm: this.guests ? 2 : this.freezes ? 1 : 0 })); this.time += span;
  }
}
