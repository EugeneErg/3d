import binary from "../../../build/core.wasm";
import type { Vec3 } from "../../math/vector";
import type { Play } from "../../world/scene";
import type { Drops, World } from "../../world/world";
import { ROOM } from "../../world/usual";
import type { Pile, Sown, Thing, Yard } from "../../world/yard";
import type { Afloat, Heard } from "../gpu/shore/coast";
import type { Crowd, Health, Note, Way } from "../way";
import { type Laid, Shelf, wake } from "./shelf";

/** Что умеет программа твёрдого, см. law.cpp. */
interface Core extends Laid {
  begin(x: number, y: number, z: number): void; fence(x: number, y: number, z: number, nx: number, ny: number, nz: number): void; stuff(what: number, kind: number, density: number, melts: number): number; plain(kind: number, density: number, rubs: number, melts: number): number; calm(): void; pull(x: number, y: number, z: number, strength: number, core: number): number;
  put(stuff: number, hx: number, hy: number, hz: number, x: number, y: number, z: number, vx: number, vy: number, vz: number, fine: number, rough: number, dice: number, warm: number): number; pack(stuff: number, hx: number, hy: number, hz: number, x: number, y: number, z: number, step: number, warm: number): number; roof(x: number, y: number, z: number): void; hurl(stuff: number, x: number, y: number, z: number, radius: number, vx: number, vy: number, vz: number, fine: number, warm: number): number;
  heap(kind: number, density: number, heaps: number, slides: number, finest: number, coarse: number): number; block(ax: number, ay: number, az: number, bx: number, by: number, bz: number): number; pile(ax: number, ay: number, az: number, bx: number, by: number, bz: number): void; pour(source: number, x: number, y: number, z: number, speed: number, volume: number, seconds: number): number; lies(k: number): number; meets(x: number, y: number, z: number, wx: number, wy: number, wz: number): number; heaped(): number; height(x: number, z: number): number; sliding(): number;
  live(seconds: number, steps: number): number; busy(): number;
  bathe(step: number): void; heard(): void; eve(): void; told(lived: number): number; hulks(): number; points(): number; spread(): number; moved(): number;
  births(): number; born(): number; mated(first: number, many: number): void; states(): number; warmed(): void; strays(): number; joined(many: number): void; hold(): void; lead(x: number, y: number, z: number): void;
  roll(): number; rolled(): number; objects(): number; parts(from: number): number; whole(from: number): number; crushed(from: number): number;
}
/** Байт в записи тела и точки для воды и застывшей частицы, чисел в записи новой частицы, как в soak.hpp и riders.hpp. */
const HULK = 192, POINT = 32, STRAY = 48, BORN = 6;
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
  private tug = ""; private dice = 77123;

  /** step – как часто в телах стоят частицы тепла, м: ими же их чувствует вода. Ноль – вокруг сухо и всё одной температуры. */
  constructor(gpu: GPUDevice, private readonly yard: Yard, private readonly world: Pick<World, "gravity" | "pulls" | "kinds" | "size" | "grip"> & Pick<Play, "reach">, private readonly step = 0) {
    if (!core) throw new Error("программа твёрдого ещё не собрана"); const law = this.core = core, { low, high } = world.reach, wide = high.map((v, a) => v - low[a]!) as Vec3;
    this.shelf = new Shelf(gpu);
    law.begin(...wide); law.bathe(step); for (let a = 0; a < 3; a++) for (const far of a === 1 ? [0] : [0, 1]) { const at = [0, 0, 0], out = [0, 0, 0]; at[a] = far ? wide[a]! : 0; out[a] = far ? -1 : 1; law.fence(at[0]!, at[1]!, at[2]!, out[0]!, out[1]!, out[2]!); }
    if (yard.grain.roof) law.roof(...wide);
    for (const { low: a, high: b } of yard.blocks ?? []) if (law.block(a[0] - low[0], a[1] - low[1], a[2] - low[2], b[0] - low[0], b[1] - low[1], b[2] - low[2]) < 0) throw new Error("слишком много полок");
    if (yard.pile) this.heap(yard.pile);
    yard.things.forEach((t, k) => { this.put(t); if (world.grip?.who === k) law.hold(); }); this.show();
  }

  private heap({ kind, blocks, finest }: Pile): void {
    const { core, world: { reach: { low: o }, kinds } } = this, m = kinds[kind]!; if (core.heap(kind, m.packs, m.heaps!, m.slides!, finest, m.grain?.size[0] ?? 0) < 0) throw new Error("слишком много веществ или полок в одной сцене");
    for (const { low, high } of blocks) core.pile(low[0] - o[0], low[1] - o[1], low[2] - o[2], high[0] - o[0], high[1] - o[1], high[2] - o[2]);
  }
  sow({ source, at, radius, speed, seconds }: Sown): void { const { low } = this.world.reach; this.core.pour(source, at[0] - low[0], at[1] - low[1], at[2] - low[2], speed, Math.PI * radius ** 2 * speed * seconds, seconds); }
  reaches(eye: Vec3, way: Vec3): number { const { low } = this.world.reach; return this.core.meets(eye[0] - low[0], eye[1] - low[1], eye[2] - low[2], ...way); }
  /** Сыпучее: сколько всего и сколько на полке, м³, едет ли; какой высоты куча на полу над точкой, м. */
  get heaped(): { volume: number; above: number; sliding: boolean } { return { volume: this.core.heaped(), above: this.core.lies(1), sliding: !!this.core.sliding() }; }
  height(x: number, z: number): number { const { low } = this.world.reach; return this.core.height(x - low[0], z - low[2]); }

  /** Умеет ли закон мять и колоть это вещество. Остальные – одно целое: их форма сразу из клеток. */
  private known(kind: number): boolean { return KNOWN.includes(this.world.kinds[kind]!.name); }
  private stuff(kind: number): number {
    let k = this.stuffs.get(kind); if (k !== undefined) return k; const m = this.world.kinds[kind]!; if (!this.known(kind) && m.grips === undefined) throw new Error(`${m.name}: не сказано, как оно трётся`); k = this.known(kind) ? this.core.stuff(KNOWN.indexOf(m.name), kind, m.packs, m.melts) : this.core.plain(kind, m.packs, m.grips!, m.melts);
    if (k < 0) throw new Error("слишком много веществ в одной сцене"); this.stuffs.set(kind, k); return k;
  }
  /** Поставить или бросить тело. */
  put({ half, radius, kind, at, speed = [0, 0, 0], warmth = ROOM }: Thing): void {
    const { core, yard: { grain: { fine, rough } }, world: { reach: { low } } } = this, here = at.map((v, a) => v - low[a]!) as Vec3, stuff = this.stuff(kind);
    if (!half) { if (!core.hurl(stuff, ...here, radius!, ...speed, fine, warmth)) return; } else if (!this.known(kind)) { if (core.pack(stuff, ...half, ...here, this.step, warmth) < 0) throw new Error("телу нет места"); }
    else { const from = core.put(stuff, ...half, ...here, ...speed, fine, rough, this.dice, warmth); if (from < 0) throw new Error("телу нет места"); this.dice += 911; this.named.push({ from, kind, at: [at[0], at[1] + half[1], at[2]] }); }
    this.count++;
  }
  /** Какие частицы тепла завести для новых тел. Потом говорят, с какого номера они стоят среди частиц и скольким хватило места (mated). */
  born(): Drops[] {
    const { core } = this, { low } = this.world.reach, n = core.births(), f = new Float32Array(core.memory.buffer, core.born(), n * BORN).slice(), out: Drops[] = [];
    for (let from = 0, to = 0; from < n; from = to) {
      const made = f[from * BORN + 4]!, warmth = f[from * BORN + 5]!; while (to < n && f[to * BORN + 4] === made && f[to * BORN + 5] === warmth) to++;
      const drops = new Float32Array((to - from) * 6), bulks = new Float32Array(to - from); for (let p = from; p < to; p++) { for (let a = 0; a < 3; a++) drops[(p - from) * 6 + a] = f[p * BORN + a]! + low[a]!; bulks[p - from] = f[p * BORN + 3]!; }
      out.push({ drops, warmth, made, bulks });
    }
    return out;
  }
  /** Тяжесть меняют на ходу: своя масса на каждое притяжение. */
  private weigh(): void {
    const { gravity: g, pulls, reach: { low, high } } = this.world, tug = JSON.stringify([g, pulls]); if (tug === this.tug) return; this.tug = tug; const { core } = this, size = Math.hypot(...g); core.calm();
    if (size > 0) { const at = g.map((v, a) => (high[a]! - low[a]!) / 2 + v / size * DEEP); core.pull(at[0]!, at[1]!, at[2]!, size * DEEP ** 2, 0); }
    for (const p of pulls) core.pull(p.at[0] - low[0], p.at[1] - low[1], p.at[2] - low[2], p.strength, p.radius);
  }
  frame(_: GPUCommandEncoder, part = 1): void { this.live(part / 60); }
  /** Живёт столько секунд, сколько успевает, и говорит сколько. */
  live(seconds: number): number {
    this.weigh(); if (this.step) this.core.eve(); const until = performance.now() + SHARE; let left = seconds;
    do left -= this.core.live(left, 1); while (left > 1e-9 && performance.now() < until);
    this.show(); return seconds - left;
  }

  mated(first: number, many: number): void { this.core.mated(first, many); }
  /** С какой скоростью ведут тело, которое держат. */
  lead(speed: Vec3): void { this.core.lead(...speed); }
  /** Прожили столько секунд: какими тела начали этот кадр и что их вело, кроме воды. */
  afloat(lived: number): Afloat {
    const { core } = this, { low } = this.world.reach, many = core.told(lived), hulks = new Float32Array(core.memory.buffer, core.hulks(), many * HULK / 4).slice(), spread = core.spread();
    for (let k = 0; k < many; k++) for (const o of [0, 32]) for (let a = 0; a < 3; a++) hulks[k * HULK / 4 + o + a]! += low[a]!;
    return { many, hulks, spread, points: core.moved() ? new Uint8Array(core.memory.buffer, core.points(), spread * POINT).slice() : null };
  }
  /** Ответ видеокарты о прошлом кадре: сколько скорости вода дала телам, что от них растаяло и что застыло само. */
  hear({ hulks, states, strays }: Heard): void {
    const { core } = this, { low } = this.world.reach; new Float32Array(core.memory.buffer, core.hulks(), hulks.length).set(hulks); core.heard();
    if (states) { new Float32Array(core.memory.buffer, core.states(), states.length).set(states); core.warmed(); }
    if (strays) {
      const f = new Float32Array(strays), u = new Uint32Array(strays), row = STRAY / 4, n = f.length / row; for (let k = 0; k < n; k++) { for (let a = 0; a < 3; a++) f[k * row + a]! -= low[a]!; u[k * row + 3] = this.stuff(u[k * row + 3]!); }
      new Uint8Array(core.memory.buffer, core.strays(), strays.byteLength).set(new Uint8Array(strays)); core.joined(n);
    }
  }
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
