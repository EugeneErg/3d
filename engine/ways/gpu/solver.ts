import matter from "../../laws/matter.wgsl";
import laws from "../../laws/motion.wgsl";
import gas from "../../laws/gas.wgsl";
import change from "../../laws/change.wgsl";
import layout from "../../world/layout.wgsl";
import book from "./book.wgsl";
import cells from "./cells.wgsl";
import pockets from "./pockets.wgsl";
import gather9 from "./gather9.wgsl";
import name from "./name.wgsl";
import unite from "./unite.wgsl";
import flatten from "./flatten.wgsl";
import bubble from "./bubble.wgsl";
import enter from "./enter.wgsl";
import tally from "./tally.wgsl";
import total from "./total.wgsl";
import share from "./share.wgsl";
import count from "./count.wgsl";
import derive from "./derive.wgsl";
import trade from "./change.wgsl";
import grow from "./grow.wgsl";
import meet from "./meet.wgsl";
import merge from "./merge.wgsl";
import gain from "./gain.wgsl";
import stamp from "./stamp.wgsl";
import bubbles from "./bubbles.wgsl";
import space from "./space.wgsl";
import take from "./take.wgsl";
import trickle from "./trickle.wgsl";
import drip from "./drip.wgsl";
import level from "./level.wgsl";
import edges from "./edges.wgsl";
import inflow from "./inflow.wgsl";
import ready from "./ready.wgsl";
import weigh from "./weigh.wgsl";
import answer from "./answer.wgsl";
import spread from "./spread.wgsl";
import clean from "./clean.wgsl";
import tiles from "./tiles.wgsl";
import reset from "./reset.wgsl";
import chart from "./chart.wgsl";
import scatter from "./scatter.wgsl";
import settle from "./settle.wgsl";
import relax from "./relax.wgsl";
import push from "./push.wgsl";
import slide from "./slide.wgsl";
import gather from "./gather.wgsl";
import travel from "./travel.wgsl";
import crowd from "./crowd.wgsl";
import shift from "./shift.wgsl";
import audit from "./audit.wgsl";
import type { Substance } from "../../matter/substances";
import type { Scene, Vec3 } from "../../world/scene";

export interface Hand { at: Vec3; speed: Vec3; radius: number }

const WORLD_BYTES = 208 + 8 * 64 + 64 * 16;
/** Числа одной смеси: восемь веществ, тепло и запас до шестнадцати байт. */
const MIX = 12, CELL = MIX * 3, BUBBLE = 12 + MIX, HEAT = 8, PAGE = 52, HOMES = 5;
/** Теплота килограмма от общего нуля – твёрдого при плавлении. То же, что в laws/matter.wgsl. */
export const denseHeat = (m: Substance, t: number) => t < m.melts ? m.heatSolid * (t - m.melts) : m.fusion + m.heatLiquid * (t - m.melts);
export const gasHeat = (m: Substance, t: number) => m.fusion + m.heatLiquid * (m.boils - m.melts) + m.vaporization + m.heatGas * (t - m.boils);
/** Сверка: по каждому веществу и теплу – сколько его в жидкости, пузырях, газе, стенках, плёнке и снаружи. */
export interface Audit { homes: number[][]; given: number[] }
/** Раз во сколько проходов давления объёмы газа отвечают на напор жидкости. */
const REPLY = 4;
/** Сколько пузырей ведём сразу. То же число в bubbles.wgsl. */
export const MANY = 1536;

/** Ведёт сцену по закону движения целиком на видеокарте. */
export class Solver {
  readonly place: GPUBuffer;
  /** Стенка, количество газа, место под пузырями – на клетку. */
  readonly room: GPUBuffer;
  /** Скорость на гранях и наполненность. */
  readonly flow: GPUBuffer;
  readonly capacity: number;
  readonly steps: number;
  private readonly spares: number;
  count = 0;
  hand: Hand | null = null;
  private readonly world: GPUBuffer;
  readonly motion: GPUBuffer;
  /** Смесь каждой частицы. */
  readonly mixes: GPUBuffer;
  /** Смеси клеток: тело, плёнка, крупинки. */
  readonly store: GPUBuffer;
  readonly seen: GPUBuffer;
  readonly bubbles: GPUBuffer;
  private readonly tasks: Record<"speed" | "room" | "spread" | "count" | "gas" | "cells" | "bubble" | "drip" | "chart" | "speedTiles" | "roomTiles" | "audit", GPUBindGroup>;
  private readonly sums: GPUBuffer;
  /** Сколько вещества и тепла долили в сцену после начала. */
  private readonly given = new Array<number>(9).fill(0);
  private readonly units: { joule: number; sumKg: number; sumJoule: number; whole: number };
  private time = 0;
  private readonly work: GPUBuffer;
  private readonly owned: GPUBuffer[] = [];

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly scene: Scene) {
    const { cells, size, solid, kinds, substance } = scene;
    const nodes = (cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1);
    // Запас частиц под капли: мест для заявок хватает на три частицы с клетки.
    this.spares = scene.sites.length ? Math.min(nodes * 3, 12_000) : 0;
    this.capacity = scene.capacity + this.spares;
    // Частица не должна проскакивать больше двух с половиной клеток за шаг.
    this.steps = Math.ceil(scene.topSpeed / 60 / (2.5 * size));
    const whole = substance.density * size ** 3, full = gasHeat(substance, substance.boils) + 2e5, all = whole / scene.rest * this.capacity;
    this.units = { whole, joule: whole * full / 2 ** 29, sumKg: all / 2 ** 30, sumJoule: all * full / 2 ** 30 };
    const storage = GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC;
    const make = (bytes: number, usage: number = storage) => {
      const b = gpu.createBuffer({ size: bytes, usage });
      this.owned.push(b);
      return b;
    };
    this.world = make(WORLD_BYTES, GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST);
    this.place = make(this.capacity * 16);
    this.motion = make(this.capacity * 48);
    this.mixes = make(this.capacity * MIX * 4);
    this.store = make(nodes * CELL * 4); this.seen = make(nodes * 16);
    const book = make(nodes * PAGE * 4), pile = make(nodes * 96), flow = make(nodes * 16), before = make(nodes * 16), ease = make(nodes * 16);
    const press = make(nodes * 4), squeeze = make(nodes * 4), room = make(nodes * 16);
    this.room = room; this.flow = flow;
    // Чем сцена заполнена с самого начала: газ там, где нет ни стенки, ни жидкости; стенки – своим веществом.
    const start = scene.start(), taken = new Set<number>();
    for (let p = 0; p < start.length; p += 6) {
      const [i, j, k] = [0, 1, 2].map(a => Math.min(cells[a]! - 1, Math.floor(start[p + a]! / size)));
      taken.add(i! + (cells[0] + 1) * (j! + (cells[1] + 1) * k!));
    }
    const places = new Float32Array(nodes * 4), body = new Float32Array(nodes * CELL), feel = new Float32Array(nodes * 4);
    const moles = scene.outside * 101325 * size ** 3 / (8.314 * scene.outsideWarmth), air = [scene.outsideVapour, 1 - scene.outsideVapour];
    solid.forEach((k, i) => {
      const inside = i % (cells[0] + 1) < cells[0] && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) < cells[1] && i < (cells[0] + 1) * (cells[1] + 1) * cells[2];
      places[i * 4] = k;
      if (!inside) return;
      if (k === 1) {
        // Дно греется плитой вместе с жидкостью; остальные стенки – комнатные, если есть плита.
        const n = scene.made[i]!, m = kinds[n]!, thick = scene.thick[n]!, base = scene.stove > 0 && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) === 0;
        const t = !scene.stove || base ? scene.warmth : scene.outsideWarmth, kg = m.density * size * size * thick;
        places[i * 4 + 1] = base ? scene.stove : 0; places[i * 4 + 3] = thick; feel[i * 4] = t;
        body[i * CELL + n] = kg; body[i * CELL + HEAT] = kg * denseHeat(m, t);
      } else if (!taken.has(i)) {
        [0, 1].forEach(n => { const kg = moles * air[n]! * kinds[n]!.molar; body[i * CELL + n] = kg; body[i * CELL + HEAT]! += kg * gasHeat(kinds[n]!, scene.outsideWarmth); });
        feel[i * 4] = scene.outsideWarmth;
      } else feel[i * 4] = scene.warmth;
    });
    gpu.queue.writeBuffer(room, 0, places); gpu.queue.writeBuffer(this.store, 0, body); gpu.queue.writeBuffer(this.seen, 0, feel);
    const list = make(Math.ceil(cells[0] / 8) * Math.ceil(cells[1] / 4) * Math.ceil(cells[2] / 4) * 8);
    this.work = make(24, storage | GPUBufferUsage.INDIRECT);
    // Ямки на стенках, где рождаются пузыри.
    const pits = make(Math.max(1, scene.sites.length) * 32), tray = make((MANY + 1) * 64);
    gpu.queue.writeBuffer(pits, 0, new Float32Array(scene.sites.flatMap(p => [...p.at, p.need, ...p.normal, 0])));
    this.bubbles = make(MANY * BUBBLE * 4); this.sums = make(HOMES * 9 * 4);
    // Кому какие восемь полок нужны. Порядок – номера привязок в программах.
    const task = (...b: GPUBuffer[]) => gpu.createBindGroup({ layout: pipes.layout, entries: [this.world, ...b].map((buffer, binding) => ({ binding, resource: { buffer } })) });
    const { place, motion, mixes, seen, store } = this;
    this.tasks = {
      speed: task(place, motion, pile, flow, before, ease, press, room), room: task(place, motion, pile, flow, before, ease, squeeze, room),
      spread: task(place, motion, pile, flow, before, mixes, press, room), count: task(place, motion, book, flow, before, mixes, press, room),
      gas: task(book, seen, pile, flow, before, ease, press, room), cells: task(book, seen, pile, flow, before, store, press, room),
      bubble: task(this.bubbles, tray, book, seen, before, pits, press, room), drip: task(place, motion, pile, book, before, mixes, store, room),
      chart: task(list, this.work, pile, flow, before, ease, press, room),
      speedTiles: task(list, motion, pile, flow, before, ease, press, room), roomTiles: task(list, motion, pile, flow, before, ease, squeeze, room),
      audit: task(this.bubbles, tray, this.sums, mixes, before, store, press, room),
    };
    this.add(start); this.given.fill(0);
    if (this.spares) {
      this.gpu.queue.writeBuffer(this.place, this.count * 16, new Float32Array(Array.from({ length: this.spares * 4 }, (_, i) => i % 4 === 1 ? -1000 : 0)));
      this.count += this.spares;
    }
    this.tell(1 / 60 / this.steps);
  }

  /** Добавляет частицы: по шесть чисел, место и скорость. */
  add(data: Float32Array): void {
    const n = Math.min(data.length / 6, this.capacity - this.count);
    if (n <= 0) return;
    const place = new Float32Array(n * 4), motion = new Float32Array(n * 12), mixes = new Float32Array(n * MIX);
    const s = this.scene.substance, kg = this.units.whole / this.scene.rest, heat = kg * denseHeat(s, this.scene.warmth);
    for (let p = 0; p < n; p++) {
      for (let c = 0; c < 3; c++) { place[p * 4 + c] = data[p * 6 + c]!; motion[p * 12 + c * 4] = data[p * 6 + 3 + c]!; }
      mixes[p * MIX] = kg; mixes[p * MIX + HEAT] = heat;
    }
    this.gpu.queue.writeBuffer(this.place, this.count * 16, place);
    this.gpu.queue.writeBuffer(this.motion, this.count * 48, motion);
    this.gpu.queue.writeBuffer(this.mixes, this.count * MIX * 4, mixes);
    this.count += n; this.given[0]! += kg * n; this.given[HEAT]! += heat * n;
  }

  /** Сверка книги: что где лежит, кг и Дж. Последняя строка – снаружи. */
  async audit(): Promise<Audit> {
    const { gpu, pipes, sums, store, units } = this, nodes = store.size / (CELL * 4), given = [...this.given];
    const out = gpu.createBuffer({ size: sums.size + 48, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder();
    e.clearBuffer(sums);
    const pass = e.beginComputePass();
    pass.setBindGroup(0, this.tasks.audit);
    [this.count, MANY, nodes].forEach((n, i) => { const g = Math.ceil(n / 64), wide = Math.max(1, Math.min(g, 1024)); pass.setPipeline(pipes.audit[i]!); pass.dispatchWorkgroups(wide, Math.ceil(g / wide)); });
    pass.end();
    e.copyBufferToBuffer(sums, 0, out, 0, sums.size); e.copyBufferToBuffer(store, (nodes - 1) * CELL * 4, out, sums.size, 48);
    gpu.queue.submit([e.finish()]); await out.mapAsync(GPUMapMode.READ);
    const raw = out.getMappedRange(), n = new Int32Array(raw, 0, HOMES * 9), beyond = new Float32Array(raw, sums.size, 9);
    const homes = Array.from({ length: HOMES }, (_, h) => Array.from({ length: 9 }, (_, k) => n[h * 9 + k]! * (k === HEAT ? units.sumJoule : units.sumKg)));
    homes.push([...beyond]); out.destroy();
    return { homes, given };
  }

  /** Записывает один кадр мира, 1/60 секунды. */
  frame(encoder: GPUCommandEncoder): void {
    this.tell(1 / 60 / this.steps);
    const [x, y, z] = this.scene.cells;
    const crowd = Math.ceil(this.count / 64);
    const all: Vec3 = [Math.ceil((x + 1) / 4), Math.ceil((y + 1) / 4), Math.ceil((z + 1) / 4)];
    const pass = encoder.beginComputePass();
    const run = (pipe: GPUComputePipeline, ...n: number[]) => { pass.setPipeline(pipe); pass.dispatchWorkgroups(n[0]!, n[1], n[2]); };
    const p = this.pipes;
    const listed = (pipe: GPUComputePipeline, shut: boolean) => { pass.setPipeline(pipe); pass.dispatchWorkgroupsIndirect(this.work, shut ? 12 : 0); };
    const solve = (sweeps: number, answer: GPUComputePipeline) => {
      const reply = () => { for (const pipe of [p.weigh, answer, p.spread]) listed(pipe, true); };
      for (let k = 0; k < sweeps; k++) {
        for (const pipe of k < 2 ? p.gentle : p.relax) listed(pipe, false);
        if (k % REPLY === REPLY - 1) reply();
      }
      reply();
    };
    const { tasks } = this, use = (t: GPUBindGroup) => pass.setBindGroup(0, t), enter = () => { use(tasks.cells); run(p.enter, ...all); };
    for (let s = 0; s < this.steps; s++) {
      // Перенос: частицы и газ на сетку.
      use(tasks.spread); run(p.scatter, crowd);
      use(tasks.gas); run(p.settle, ...all); run(p.level, ...all); for (const q of [p.name, p.unite, p.flatten]) run(q, ...all);
      use(tasks.cells); run(p.bubble, ...all); run(p.enter, ...all); for (const q of [p.tally, p.total, p.share, p.enter]) run(q, ...all);
      // Обмен и превращение: пишут в книгу.
      use(tasks.count); run(p.count, crowd);
      use(tasks.cells); run(p.derive, ...all); run(p.trade, ...all);
      if (this.scene.sites.length) {
        use(tasks.bubble); for (const q of p.foam) run(q, MANY / 64);
        use(tasks.gas); run(p.space, ...all);
      }
      // Книга.
      enter(); use(tasks.count); run(p.take, crowd);
      if (this.spares) { use(tasks.cells); run(p.trickle, ...all); run(p.enter, ...all); use(tasks.drip); run(p.drip, ...all); }
      // Движение.
      use(tasks.gas); run(p.edges, ...all);
      use(tasks.speed); run(p.inflow, ...all);
      use(tasks.gas); run(p.ready[0]!, ...all);
      use(tasks.chart); run(p.reset, 1); run(p.chart, Math.ceil(x / 32), Math.ceil(y / 16), Math.ceil(z / 16));
      use(tasks.speedTiles); listed(p.spread, true); solve(this.scene.sweeps, p.answer[0]!);
      use(tasks.speed); run(p.push, ...all); run(p.slide, ...all); run(p.gather, crowd);
      use(tasks.room); run(p.crowd, ...all); run(p.ready[1]!, ...all);
      use(tasks.roomTiles); solve(Math.ceil(this.scene.sweeps / 2), p.answer[1]!);
      use(tasks.room); run(p.push, ...all); run(p.slide, ...all); run(p.shift, crowd);
      use(tasks.gas); run(p.clean, ...all);
    }
    pass.end();
  }

  free(): void { for (const b of this.owned) b.destroy(); }

  private tell(dt: number): void {
    const raw = new ArrayBuffer(WORLD_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw);
    u.set([...this.scene.cells, this.count]);
    f.set([...this.scene.gravity, dt, this.scene.size, this.scene.rest, this.scene.mesh ? 1 : 0, this.hand?.radius ?? 0], 4);
    const { scene, units } = this, m = scene.substance;
    f.set([m.density, scene.outside, units.whole], 20); u[23] = scene.kinds.length;
    scene.pulls.forEach((p, i) => f.set([...p.at, p.strength], 24 + i * 4));
    f.set([m.tension, m.wets, this.time], 40); u[43] = scene.sites.length;
    f.set([scene.outsideWarmth, scene.outsideVapour], 44); u[46] = this.spares; f[47] = scene.gap ? 1 : 0;
    f.set([units.joule, units.sumKg, units.sumJoule], 48);
    scene.kinds.forEach((k, i) => f.set([k.density, k.molar, k.melts, k.boils, k.fusion, k.vaporization, k.heatSolid, k.heatLiquid, k.heatGas, k.conductsSolid, k.conducts, k.conductsGas, k.swells, k.viscosity, k.loosens, k.dims], 52 + i * 16));
    this.time += 1 / 60;
    if (this.hand) { f.set(this.hand.at, 12); f.set(this.hand.speed, 16); }
    this.gpu.queue.writeBuffer(this.world, 0, raw);
  }
}

/** Готовые программы видеокарты. Собираются один раз на все сцены. */
export class Pipes {
  readonly layout: GPUBindGroupLayout;
  readonly scatter; readonly settle; readonly level; readonly edges; readonly inflow; readonly push; readonly slide; readonly gather; readonly crowd; readonly shift;
  /** Разметка объёмов газа и делёж газа внутри них. */
  readonly name; readonly unite; readonly flatten; readonly bubble; readonly tally; readonly total; readonly share;
  readonly ready: GPUComputePipeline[]; readonly answer: GPUComputePipeline[];
  readonly weigh; readonly spread; readonly clean; readonly reset; readonly chart;
  /** Обмен пишет в книгу, книга применяет к клеткам (enter) и частицам (take). */
  readonly count; readonly derive; readonly trade; readonly enter; readonly take; readonly drip; readonly trickle; readonly space;
  /** Пузыри: вырасти, встретиться, слиться, занять место. */
  readonly foam: GPUComputePipeline[];
  readonly audit: GPUComputePipeline[];
  readonly gentle: GPUComputePipeline[];
  readonly relax: GPUComputePipeline[];

  constructor(gpu: GPUDevice) {
    this.layout = gpu.createBindGroupLayout({
      entries: Array.from({ length: 9 }, (_, binding) => ({
        binding, visibility: GPUShaderStage.COMPUTE, buffer: { type: binding ? "storage" as const : "uniform" as const },
      })),
    });
    const layoutAll = gpu.createPipelineLayout({ bindGroupLayouts: [this.layout] });
    const make = (label: string, text: string, constants?: Record<string, number>) => gpu.createComputePipeline({
      label, layout: layoutAll,
      compute: { module: gpu.createShaderModule({ label, code: layout + laws + gas + matter + change + text }), entryPoint: "main", constants },
    });
    // Полка книги у программ для частиц и пузырей третья, у программ для клеток первая.
    const line = (n: number) => `@group(0) @binding(${n}) var<storage, read_write> book: array<atomic<i32>>;\n${book}`;
    const board = pockets + line(1), cell = board + cells, grain = line(3);
    const shelf = `@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;\n@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;\n`;
    this.scatter = make("scatter", scatter); this.settle = make("settle", settle);
    this.level = make("level", level); this.edges = make("edges", edges); this.inflow = make("inflow", inflow);
    this.push = make("push", push); this.slide = make("slide", slide); this.gather = make("gather", travel + gather);
    this.crowd = make("crowd", crowd); this.shift = make("shift", travel + shift);
    this.name = make("name", pockets + name); this.unite = make("unite", pockets + unite); this.flatten = make("flatten", pockets + flatten);
    this.bubble = make("bubble", cell + bubble); this.tally = make("tally", cell + tally);
    this.total = make("total", cell + gather9 + total); this.share = make("share", cell + gather9 + share);
    this.enter = make("enter", cell + enter); this.derive = make("derive", cell + derive); this.trade = make("trade", cell + trade);
    this.count = make("count", grain + shelf + count); this.take = make("take", grain + shelf + take); this.space = make("space", board + space);
    this.trickle = make("trickle", line(1) + cells + trickle); this.drip = make("drip", drip);
    this.foam = Object.entries({ grow, meet, merge, gain, stamp }).map(([n, text]) => make(n, bubbles + book + text));
    this.audit = [0, 1, 2].map(who => make("audit", cells + audit, { who }));
    const both = (n: string, text: string) => [0, 1].map(task => make(n, pockets + text, { task }));
    this.ready = both("ready", ready); this.answer = both("answer", tiles + answer);
    this.weigh = make("weigh", pockets + tiles + weigh); this.spread = make("spread", pockets + tiles + spread);
    this.reset = make("reset", reset); this.chart = make("chart", pockets + tiles + chart); this.clean = make("clean", line(1) + clean);
    const pair = (haste: number) => [0, 1].map(colour => make("relax", tiles + relax, { colour, haste }));
    this.gentle = pair(1.2); this.relax = pair(1.86);
  }
}
