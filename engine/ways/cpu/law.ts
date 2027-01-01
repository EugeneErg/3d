import binary from "../../../build/core.wasm";
import type { Vec3 } from "../../math/vector";
import { tossed, type Throw } from "../../world/acts";
import type { Play } from "../../world/scene";
import type { World } from "../../world/world";
import type { Thing, Yard } from "../../world/yard";
import type { Afloat } from "../gpu/shore/coast";
import type { Crowd, Health, Note, Way } from "../way";
import { type Laid, Shelf, wake } from "./shelf";

/** Что умеет программа твёрдого, см. law.cpp. */
interface Core extends Laid {
  begin(x: number, y: number, z: number): void; fence(x: number, y: number, z: number, nx: number, ny: number, nz: number): void; stuff(what: number, kind: number, density: number): number; calm(): void; pull(x: number, y: number, z: number, strength: number): number;
  put(stuff: number, hx: number, hy: number, hz: number, x: number, y: number, z: number, vx: number, vy: number, vz: number, fine: number, rough: number, dice: number): number; roof(x: number, y: number, z: number): void; hurl(stuff: number, x: number, y: number, z: number, radius: number, vx: number, vy: number, vz: number, fine: number): number;
  live(seconds: number, steps: number): number; busy(): number;
  bathe(step: number): void; heard(): void; eve(): void; told(lived: number): number; hulks(): number; points(): number; spread(): number; moved(): number;
  roll(): number; rolled(): number; objects(): number; parts(from: number): number; whole(from: number): number; crushed(from: number): number;
}
/** Байт в записи тела и точки для воды, как в soak.hpp. */
const HULK = 192, POINT = 32;
/** Номера веществ, которые эта программа знает: порядок – matterOf в law.cpp. Вода здесь твёрдая, лёд. */
const KNOWN = ["Гранит", "Вода", "Стекло", "Сталь", "Свинец", "Резина", "Сосна"];
/** Сколько миллисекунд кадра можно отдать удару: остальное – рисунку. Не успели – замедлится время, а не картинка. */
const SHARE = 10;
/** Равномерная тяжесть – это далёкая большая масса, м: на такой глубине направление по сцене уже не меняется. */
const DEEP = 6.371e6;

let core: Core | null = null;
/** Собирает программу. Браузер собирает большую только не сразу, поэтому до первой сцены её надо дождаться. */
export async function ready(): Promise<void> { core ??= await wake<Core>(binary); }

/** Мир твёрдых тел, которые мнутся, колются и крошатся. Тел десятки, а трещины идут по одной, поэтому считает процессор; рисует видеокарта. */
export class Law implements Way {
  count = 0; readonly full = false; readonly sight = { things: this }; private readonly shelf: Shelf;
  private readonly core: Core; private readonly stuffs = new Map<number, number>(); private readonly named: { from: number; kind: number; at: Vec3 }[] = [];
  private tug = ""; private wet = false;

  constructor(gpu: GPUDevice, private readonly yard: Yard, private readonly world: Pick<World, "gravity" | "pulls" | "kinds" | "size"> & Pick<Play, "reach">) {
    if (!core) throw new Error("программа твёрдого ещё не собрана"); const law = this.core = core, { low, high } = world.reach, wide = high.map((v, a) => v - low[a]!) as Vec3;
    this.shelf = new Shelf(gpu);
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
  private show(): void { this.shelf.show(this.core, this.world.reach.low); }
  get edition(): number { return this.shelf.edition; } get layout(): number { return this.shelf.edition; } get slots(): number { return this.shelf.slots; }
  get body(): GPUBuffer { return this.shelf.body; } get shape(): GPUBuffer { return this.shelf.shape; } get seams(): GPUBuffer { return this.shelf.seams; } get rests(): GPUBuffer { return this.shelf.rests; }

  /** Всё, что едет целиком: куски, обломки, шары, песчинки. */
  roll(): { kind: number; mass: number; at: Vec3; speed: Vec3 }[] {
    const { core } = this, { low } = this.world.reach, n = core.roll(), f = new Float32Array(core.memory.buffer, core.rolled(), n * 8);
    return Array.from({ length: n }, (_, k) => { const v = f.subarray(k * 8, k * 8 + 8); return { kind: v[7]!, mass: v[3]!, at: [v[0]! + low[0], v[1]! + low[1], v[2]! + low[2]] as Vec3, speed: [v[4]!, v[5]!, v[6]!] as Vec3 }; });
  }

  get notes(): Note[] {
    const { core } = this;
    return this.named.map(({ from, kind, at }) => { const parts = core.parts(from), dent = core.crushed(from) * 1000; return { at, title: this.world.kinds[kind]!.name === "Вода" ? "Лёд" : this.world.kinds[kind]!.name, text: !parts ? "песок" : !core.whole(from) ? parts === 1 ? "отколот край" : `${parts} ${count(parts)}` : dent < 0.1 ? "цел" : `смят на ${dent.toFixed(1).replace(".", ",")} мм` }; });
  }
  async crowd(): Promise<Crowd> { return { objects: this.core.objects(), particles: this.shelf.filled }; }
  async health(): Promise<Health> { return { ...this.shelf.health(), gone: 0, lost: 0 }; }
  async save(): Promise<null> { return null; }
  load(): never { throw new Error("Этот мир повторяют по записи действий"); }
  free(): void { this.shelf.free(); }
}
const count = (n: number) => n % 10 === 1 && n % 100 !== 11 ? "кусок" : n % 10 > 1 && n % 10 < 5 && (n % 100 < 10 || n % 100 > 20) ? "куска" : "кусков";
