import type { World } from "../../../world/world";
import { read } from "../../../device/read";
import type { Vec3 } from "../../../math/vector";
import { tossed, type Throw } from "../../../world/acts";
import type { Play } from "../../../world/scene";
import type { Thing, Yard } from "../../../world/yard";
import type { Crowd, Health, Way } from "../../way";
import { Calm, Census, fastestNow } from "../census";
import type { BodyPipes } from "./pipes";
import { Shelves } from "./shelves";
import { restored, taken } from "./snapshot";
import { ALIVE, HEAD, LIGHT, LINKS, MOST, pack, RECORD, SHAPE, sizesOf } from "./store";
import { Strokes } from "./strokes";

/** Мелких шагов в кадре: столько нужно, чтобы груда улеглась (ways.md: при пяти не успокаивались шесть груд из шестнадцати, при двенадцати – ни одна). */
const STEPS = 12;
/** За один поиск касаний самое быстрое не должно уехать дальше этой доли самого маленького тела. */
const HOP = 0.5;
/** Столько тел ещё выгодно считать одной пачкой, см. whole.wgsl. На ответ не влияет: он тот же до бита. */
const FEW = 64;
/** Медленнее стольких м/с – стоит. */
const STILL = 0.002;

/** Мир твёрдых тел: летят, падают, касаются, раскалываются. Частиц и клеток не знает. Сами дела – strokes, память – shelves, запись мира – snapshot. */
export class Bodies implements Way {
  /** Сколько тел поставлено страницей. */
  count = 0; edition = 0; layout = 0;
  private readonly shelves: Shelves; private readonly strokes: Strokes; private readonly census: Census; private readonly calm = new Calm(STILL);
  private readonly seats: number; private readonly crumb: number;
  /** Сколько из поставленных не закреплено, размер самого маленького и тяжесть, при которой мир засыпал. */
  private moving = 0; private least = Infinity; private tug = "";
  /** Сколько раз за step искать касания и сколько мелких шагов после каждого поиска. */
  private looks = 1; private each = 1;

  constructor(private readonly gpu: GPUDevice, pipes: BodyPipes, yard: Pick<Yard, "seats" | "shards" | "crumb">, private readonly world: Pick<World, "gravity" | "pulls" | "kinds" | "size"> & Pick<Play, "reach">) {
    this.seats = yard.seats; this.crumb = yard.crumb;
    this.shelves = new Shelves(gpu, pipes, yard, world.kinds); this.strokes = new Strokes(pipes, this.shelves); this.census = new Census(gpu, this.shelves);
  }

  get full(): boolean { return this.count >= this.seats; }
  /** Сколько тел может двигаться, вместе с осколками. Об осколках видеокарта рассказывает с опозданием на кадр-другой. */
  private get afoot(): number { return this.moving + this.census.tally.flowing; }
  async crowd(): Promise<Crowd> { return { objects: this.afoot, particles: 0 }; }
  readonly sight = { things: this };
  get body(): GPUBuffer { return this.shelves.body; }
  get shape(): GPUBuffer { return this.shelves.shape; }
  get seams(): GPUBuffer { return this.shelves.seams; }
  get rests(): GPUBuffer { return this.shelves.rests; }
  /** Счета мира тел: сюда вода пишет, чем их ускоряет. */
  get crowded(): GPUBuffer { return this.shelves.crowd; }
  /** Сколько мест на полках тел: свои и для осколков. Пустые места помечены alive = 0. */
  get slots(): number { return this.shelves.slots; }

  toss(tool: Throw, eye: Vec3, to: Vec3): void { this.add(tossed(tool, this.world, eye, to)); }

  async health(): Promise<Health> {
    const { gpu, shelves } = this, f = new Float32Array(await read(gpu, shelves.body)), u = new Uint32Array(f.buffer), head = new Uint32Array(await read(gpu, shelves.crowd, HEAD * 4));
    const h = { firm: 0, gone: 0, bad: 0, lost: Math.max(0, head[MOST]! - shelves.pairs) };
    for (let k = 0; k < shelves.slots; k++) { const o = k * RECORD; if (!u[o + ALIVE]) { if (k < this.count) h.gone++; } else if (Number.isNaN(f[o + 1]!)) h.bad++; else if (f[o + LIGHT]) h.firm++; }
    return h;
  }

  save(): Promise<Uint8Array<ArrayBuffer>> { return taken(this.shelves); }
  load(state: Uint8Array): void { const { count, moving } = restored(this.shelves, state); this.count = count; this.moving = moving; this.stirred(0); }

  /** Ставит тело в мир. Нет места – не поместилось, и вернёт false. */
  add(thing: Thing): boolean {
    if (this.full) return false;
    const { gpu: { queue }, shelves, count: k } = this, need = sizesOf(thing.solid), stuff = this.world.kinds[thing.kind];
    if (need.shape > SHAPE || need.links > LINKS) throw new Error("форма слишком сложная для одного тела"); if (!stuff?.firm) throw new Error("у вещества нет чисел прочности, тело из него не сделать");
    const p = pack(thing, stuff, k * SHAPE, k * LINKS); this.count++;
    queue.writeBuffer(shelves.body, k * RECORD * 4, p.record); queue.writeBuffer(shelves.shape, k * SHAPE * 16, p.shape); if (p.links.length) queue.writeBuffer(shelves.links, k * LINKS * 4, p.links);
    queue.writeBuffer(shelves.crowd, 8, new Uint32Array([this.count]));
    if (!thing.fixed) { this.moving++; this.least = Math.min(this.least, thing.solid.reach); }
    this.stirred(thing.fixed ? 0 : Math.hypot(...(thing.speed ?? [0, 0, 0]))); return true;
  }
  /** Мир изменили снаружи. fast – как быстро влетело то, что добавили. */
  private stirred(fast: number): void { this.edition++; this.layout++; this.calm.wake(); this.census.joined(0, fast, 0); }

  /** Записывает кусок мира длиной в part шестидесятых секунды. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part = 1): void {
    if (this.sleeps()) return;
    this.begin(part, 1); const pass = encoder.beginComputePass(); this.step(pass); pass.end(); this.end(encoder);
  }
  /** Никто не движется и ничего не менялось. */
  private sleeps(): boolean {
    const { census: { tally }, world: { gravity, pulls } } = this, tug = [...gravity, ...pulls.flatMap(p => [...p.at, p.strength, p.radius])].join();
    // Поменяли тяжесть – всё просыпается.
    if (tug !== this.tug) { this.tug = tug; this.calm.wake(); }
    return this.calm.asleep(tally) || !this.count;
  }
  /** Кадр по частям: сначала begin, потом столько раз step, сколько обещано, потом end. Между шагами тела может толкать кто-то ещё. */
  begin(part: number, pieces: number): void {
    const { census: { tally }, world: { gravity, pulls } } = this, span = part / 60 / pieces, pull = Math.hypot(...gravity) + pulls.reduce((s, p) => s + p.strength / p.radius ** 2, 0), steps = Math.max(1, Math.ceil(STEPS * part / pieces));
    this.edition++; this.layout++;
    const looks = this.looks = Math.min(steps, Math.max(1, Math.ceil(fastestNow(tally, pull) * span / (HOP * this.least)))), each = this.each = Math.ceil(steps / looks);
    this.tell(span / (each * looks), each + 1, pull);
  }
  step(pass: GPUComputePassEncoder): void { for (let look = 0; look < this.looks; look++) this.strokes.look(pass, this.each, this.afoot <= FEW); }
  end(encoder: GPUCommandEncoder): void {
    const { shelves, strokes } = this; encoder.clearBuffer(shelves.crowd, 4, 4);
    this.census.take(encoder, pass => strokes.census(pass), () => encoder.copyBufferToBuffer(shelves.crowd, 0, shelves.counted, 0, 8));
  }

  free(): void { this.census.free(); this.shelves.free(); }

  /** Паспорт двора, порядок чисел – как у Yard в body.wgsl. dt – шаг, с; на ahead шагов вперёд ищем касания; pull – сильнее ускорения здесь не бывает. */
  private tell(dt: number, ahead: number, pull: number): void {
    const { gravity, pulls } = this.world, raw = new ArrayBuffer(this.shelves.yard.size), f = new Float32Array(raw);
    f.set([...gravity, dt, this.crumb ** 3, dt * ahead]); new Uint32Array(raw)[6] = this.shelves.pairs; f[7] = pull;
    f.set(pulls.flatMap(p => [...p.at, p.strength]), 8); f.set(pulls.map(p => p.radius), 16); this.gpu.queue.writeBuffer(this.shelves.yard, 0, raw);
  }
}
