import binary from "../../../build/core.wasm";
import type { Vec3 } from "../../math/vector";
import { tossed, type Throw } from "../../world/acts";
import type { Play } from "../../world/scene";
import type { World } from "../../world/world";
import type { Thing, Yard } from "../../world/yard";
import type { Afloat } from "../gpu/shore/coast";
import type { Crowd, Health, Note, Way } from "../way";

/** Что умеет программа твёрдого, см. law.cpp. */
interface Core {
  memory: WebAssembly.Memory; __wasm_call_ctors(): void;
  begin(x: number, y: number, z: number): void; fence(x: number, y: number, z: number, nx: number, ny: number, nz: number): void; stuff(what: number, kind: number, density: number): number; calm(): void; pull(x: number, y: number, z: number, strength: number): number;
  put(stuff: number, hx: number, hy: number, hz: number, x: number, y: number, z: number, vx: number, vy: number, vz: number, fine: number, rough: number, dice: number): number; roof(x: number, y: number, z: number): void; hurl(stuff: number, x: number, y: number, z: number, radius: number, vx: number, vy: number, vz: number, fine: number): number;
  live(seconds: number, steps: number): number; busy(): number; lay(): number; laid(): number; records(): number; planes(): number; rests(): number; seams(): number;
  bathe(step: number): void; heard(): void; eve(): void; told(lived: number): number; hulks(): number; points(): number; spread(): number; moved(): number;
  roll(): number; rolled(): number; objects(): number; parts(from: number): number; whole(from: number): number; crushed(from: number): number;
}
/** Байт в записи тела и точки для воды (soak.hpp), чисел в записи тела для картинки и мест на полках (law.cpp). */
const HULK = 192, POINT = 32, ROW = 32, SLOTS = 6144, FACES = SLOTS * 14, ALIVE = 31;
/** Номера веществ, которые эта программа знает: порядок – matterOf в law.cpp. Вода здесь твёрдая, лёд. */
const KNOWN = ["Гранит", "Вода", "Стекло", "Сталь", "Свинец", "Резина", "Сосна"];
/** Сколько миллисекунд кадра можно отдать удару: остальное – рисунку. Не успели – замедлится время, а не картинка. */
const SHARE = 10;
/** Равномерная тяжесть – это далёкая большая масса, м: на такой глубине направление по сцене уже не меняется. */
const DEEP = 6.371e6;

let core: Core | null = null;
/** Собирает программу. Браузер собирает большую только не сразу, поэтому до первой сцены её надо дождаться. */
export async function ready(): Promise<void> { if (core) return; const made = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core; made.__wasm_call_ctors(); core = made; }

/** Мир твёрдых тел, которые мнутся, колются и крошатся. Тел десятки, а трещины идут по одной, поэтому считает процессор; рисует видеокарта. */
export class Law implements Way {
  count = 0; edition = 0; layout = 0; readonly full = false; readonly slots = SLOTS; readonly sight = { things: this };
  readonly body: GPUBuffer; readonly shape: GPUBuffer; readonly seams: GPUBuffer; readonly rests: GPUBuffer;
  private readonly core: Core; private readonly stuffs = new Map<number, number>(); private readonly named: { from: number; kind: number; at: Vec3 }[] = [];
  private filled = 0; private was = new Float32Array(0); private tug = ""; private wet = false;

  constructor(private readonly gpu: GPUDevice, private readonly yard: Yard, private readonly world: Pick<World, "gravity" | "pulls" | "kinds" | "size"> & Pick<Play, "reach">) {
    if (!core) throw new Error("программа твёрдого ещё не собрана"); const law = this.core = core, { low, high } = world.reach, wide = high.map((v, a) => v - low[a]!) as Vec3;
    const store = (size: number) => gpu.createBuffer({ size, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC });
    this.body = store(SLOTS * ROW * 4); this.shape = store(FACES * 16); this.seams = store(FACES * 4); this.rests = store(SLOTS * 16);
    law.begin(...wide); for (let a = 0; a < 3; a++) for (const far of a === 1 ? [0] : [0, 1]) { const at = [0, 0, 0], out = [0, 0, 0]; at[a] = far ? wide[a]! : 0; out[a] = far ? -1 : 1; law.fence(at[0]!, at[1]!, at[2]!, out[0]!, out[1]!, out[2]!); }
    if (yard.grain.roof) law.roof(...wide);
    yard.things.forEach((t, k) => this.put(t, k)); this.show();
  }

  private known(kind: number): number { const what = KNOWN.indexOf(this.world.kinds[kind]!.name); if (what < 0) throw new Error(`${this.world.kinds[kind]!.name}: твёрдым это вещество ещё не описано`); return what; }
  private stuff(kind: number): number { let k = this.stuffs.get(kind); if (k === undefined) { k = this.core.stuff(this.known(kind), kind, this.world.kinds[kind]!.packs); if (k < 0) throw new Error("слишком много веществ в одной сцене"); this.stuffs.set(kind, k); } return k; }
  private put({ half, radius, kind, at, speed = [0, 0, 0] }: Thing, k: number): void {
    if (!half) { this.hurl({ radius, kind, at, speed }); return; } const here = at.map((v, a) => v - this.world.reach.low[a]!) as Vec3;
    const from = this.core.put(this.stuff(kind), ...half, ...here, ...speed, this.yard.grain.fine, this.yard.grain.rough, 77123 + 911 * k); if (from < 0) throw new Error("телу нет места"); this.named.push({ from, kind, at: [at[0], at[1] + half[1], at[2]] }); this.count++;
  }
  toss(tool: Throw, eye: Vec3, to: Vec3): void {
    this.hurl(tossed(tool, this.world, eye, to));
  }
  private hurl({ radius, kind, at, speed = [0, 0, 0] }: Thing): void {
    const { low } = this.world.reach; if (this.core.hurl(this.stuff(kind), at[0] - low[0], at[1] - low[1], at[2] - low[2], radius!, ...speed, this.yard.grain.fine)) this.count++;
  }

  /** Тяжесть меняют на ходу: своя масса на каждое притяжение. */
  private weigh(): void {
    const { gravity: g, pulls, reach: { low, high } } = this.world, tug = JSON.stringify([g, pulls]); if (tug === this.tug) return; this.tug = tug; const { core } = this, size = Math.hypot(...g); core.calm();
    if (size > 0) { const at = g.map((v, a) => (high[a]! - low[a]!) / 2 + v / size * DEEP); core.pull(at[0]!, at[1]!, at[2]!, size * DEEP ** 2); }
    for (const p of pulls) core.pull(p.at[0] - low[0], p.at[1] - low[1], p.at[2] - low[2], p.strength);
  }
  frame(_: GPUCommandEncoder, part = 1): void { this.live(part / 60); }
  /** Живёт столько секунд, сколько успевает, и говорит сколько. */
  live(seconds: number): number {
    this.weigh(); if (this.wet) this.core.eve(); const until = performance.now() + SHARE; let left = seconds;
    do left -= this.core.live(left, 1); while (left > 1e-9 && performance.now() < until);
    this.show(); return seconds - left;
  }

  /** Вокруг вода: точки, которыми тела её чувствуют, стоят не реже step, м. */
  bathe(step: number): void { this.wet = true; this.core.bathe(step); }
  /** Прожили столько секунд: какими тела начали этот кадр и что их вело, кроме воды. */
  afloat(lived: number): Afloat {
    const { core } = this, { low } = this.world.reach, many = core.told(lived), hulks = new Float32Array(core.memory.buffer, core.hulks(), many * HULK / 4).slice(), spread = core.spread();
    for (let k = 0; k < many; k++) for (const o of [0, 32]) for (let a = 0; a < 3; a++) hulks[k * HULK / 4 + o + a]! += low[a]!;
    return { many, hulks, spread, points: core.moved() ? new Uint8Array(core.memory.buffer, core.points(), spread * POINT).slice() : null };
  }
  /** Сколько скорости вода дала телам за тот кадр: те же записи, что вернула видеокарта. */
  hear(hulks: Float32Array): void { const { core } = this; new Float32Array(core.memory.buffer, core.hulks(), hulks.length).set(hulks); core.heard(); }
  /** Кладёт тела на полки для картинки. Ничего не сдвинулось – картинка об этом и не узнает. */
  private show(): void {
    const { core, gpu: { queue } } = this, n = core.lay(), many = Math.max(n, this.filled), now = new Float32Array(core.memory.buffer, core.records(), n * ROW).slice();
    if (n === this.filled && now.every((v, i) => v === this.was[i] || Number.isNaN(v))) return;
    const { low } = this.world.reach, out = new Float32Array(many * ROW), sides = core.laid(); out.set(now); for (let k = 0; k < n; k++) for (let a = 0; a < 3; a++) out[k * ROW + a]! += low[a]!;
    queue.writeBuffer(this.body, 0, out); queue.writeBuffer(this.shape, 0, new Float32Array(core.memory.buffer, core.planes(), sides * 4)); queue.writeBuffer(this.seams, 0, new Uint32Array(core.memory.buffer, core.seams(), sides)); queue.writeBuffer(this.rests, 0, new Float32Array(core.memory.buffer, core.rests(), n * 4));
    this.filled = n; this.was = now; this.edition++; this.layout++;
  }

  /** Всё, что едет целиком: куски, обломки, шары, песчинки. */
  roll(): { kind: number; mass: number; at: Vec3; speed: Vec3 }[] {
    const { core } = this, { low } = this.world.reach, n = core.roll(), f = new Float32Array(core.memory.buffer, core.rolled(), n * 8);
    return Array.from({ length: n }, (_, k) => { const v = f.subarray(k * 8, k * 8 + 8); return { kind: v[7]!, mass: v[3]!, at: [v[0]! + low[0], v[1]! + low[1], v[2]! + low[2]] as Vec3, speed: [v[4]!, v[5]!, v[6]!] as Vec3 }; });
  }

  get notes(): Note[] {
    const { core } = this;
    return this.named.map(({ from, kind, at }) => { const parts = core.parts(from), dent = core.crushed(from) * 1000; return { at, title: this.world.kinds[kind]!.name === "Вода" ? "Лёд" : this.world.kinds[kind]!.name, text: !parts ? "песок" : !core.whole(from) ? parts === 1 ? "отколот край" : `${parts} ${count(parts)}` : dent < 0.1 ? "цел" : `смят на ${dent.toFixed(1).replace(".", ",")} мм` }; });
  }
  async crowd(): Promise<Crowd> { return { objects: this.core.objects(), particles: this.filled }; }
  async health(): Promise<Health> { const u = new Uint32Array(this.was.buffer), h = { firm: 0, gone: 0, bad: 0, lost: 0 }; for (let k = 0; k < this.filled; k++) { if (Number.isNaN(this.was[k * ROW + 1]!)) h.bad++; else if (u[k * ROW + ALIVE]) h.firm++; } return h; }
  async save(): Promise<null> { return null; }
  load(): never { throw new Error("Этот мир повторяют по записи действий"); }
  free(): void { for (const b of [this.body, this.shape, this.seams, this.rests]) b.destroy(); }
}
const count = (n: number) => n % 10 === 1 && n % 100 !== 11 ? "кусок" : n % 10 > 1 && n % 10 < 5 && (n % 100 < 10 || n % 100 > 20) ? "куска" : "кусков";
