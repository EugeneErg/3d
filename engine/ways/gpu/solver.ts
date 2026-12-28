import matter from "../../laws/matter.wgsl";
import laws from "../../laws/motion.wgsl";
import gas from "../../laws/gas.wgsl";
import change from "../../laws/change.wgsl";
import records from "../../world/records.wgsl";
import { BODIES, CELL, FORM as GROWN, KIN, MIX, PAGE, PART, PILE, ROW, WIDTH } from "../../world/records";
import layout from "../../world/layout.wgsl";
import book from "./book.wgsl";
import cells from "./cells.wgsl";
import pockets from "./pockets.wgsl";
import grown from "./grown.wgsl";
import name from "./name.wgsl";
import unite from "./unite.wgsl";
import flatten from "./flatten.wgsl";
import enter from "./enter.wgsl";
import tally from "./tally.wgsl";
import even from "./even.wgsl";
import give from "./yield.wgsl";
import air from "./air.wgsl";
import pool from "./pool.wgsl";
import still from "./still.wgsl";
import berth from "./berth.wgsl";
import wind from "./wind.wgsl";
import drift from "./drift.wgsl";
import gust from "./gust.wgsl";
import strain from "./strain.wgsl";
import slack from "./ease.wgsl";
import blow from "./blow.wgsl";
import outrun from "./outrun.wgsl";
import convey from "./convey.wgsl";
import cloud from "./cloud.wgsl";
import count from "./count.wgsl";
import derive from "./derive.wgsl";
import trade from "./change.wgsl";
import take from "./take.wgsl";
import level from "./level.wgsl";
import swirl from "./swirl.wgsl";
import drag from "./drag.wgsl";
import edges from "./edges.wgsl";
import inflow from "./inflow.wgsl";
import ready from "./ready.wgsl";
import weigh from "./weigh.wgsl";
import answer from "./answer.wgsl";
import spread from "./spread.wgsl";
import tiles from "./tiles.wgsl";
import reset from "./reset.wgsl";
import chart from "./chart.wgsl";
import scatter from "./scatter.wgsl";
import settle from "./settle.wgsl";
import relax from "./relax.wgsl";
import extend from "./extend.wgsl";
import inside from "./inside.wgsl";
import push from "./push.wgsl";
import slide from "./slide.wgsl";
import gather from "./gather.wgsl";
import travel from "./travel.wgsl";
import hull from "./hull.wgsl";
import { Clumps, touches } from "./clumps";
import crowd from "./crowd.wgsl";
import shift from "./shift.wgsl";
import audit from "./audit.wgsl";
import { spanOf, type Substance } from "../../matter/substances";
import { densityOf, type Drops, type Grip, type Scene, type Vec3 } from "../../world/scene";

export interface Hand { at: Vec3; speed: Vec3; radius: number; /** Куда вытянута, единичный вектор. */ way: Vec3; /** Ньютоны на кубометр: тяжёлое сдвинуть труднее. */ force: number }

const WORLD_BYTES = 224 + 32 + 8 * 80 + 64 * 16;
/** Движение частицы: по каждой оси скорость и как она меняется вокруг. */
const ROWS = 12;
const HEAT = 8, HOMES = 5;
/** Теплота килограмма от общего нуля – твёрдого при плавлении. То же, что в laws/matter.wgsl. */
export const denseHeat = (m: Substance, t: number) => t < m.melts ? m.heatSolid * (t - m.melts) : m.fusion + m.heatLiquid * (t - m.melts);
export const gasHeat = (m: Substance, t: number) => m.fusion + m.heatLiquid * (m.boils - m.melts) + m.vaporization + m.heatGas * (t - m.boils);
/** Температура смеси, у которой kg[k] – массы, а последнее, восьмое, число – тепло. То же, что denseWarmth. */
export function warmthOf(kinds: Substance[], mix: number[]): number {
  let lo = 1, hi = 6000;
  for (let n = 0; n < 40; n++) { const t = (lo + hi) / 2; if (kinds.reduce((s, m, k) => s + mix[k]! * denseHeat(m, t), 0) > mix[HEAT]!) hi = t; else lo = t; }
  return lo;
}
/** Сверка: по каждому веществу и теплу – сколько его в жидкости, газе, стенках, плёнке, тумане и снаружи. */
export interface Audit { homes: number[][]; given: number[] }
/** Раз во сколько проходов давления объёмы газа отвечают на напор жидкости. */
const REPLY = 4;
/** Как быстро держатель ведёт кусок, м/с. */
const ARM = 0.15;
/** На сколько частей делится перенос газа за шаг: он бывает быстрее клетки за шаг. */
const PARTS = 4;
/** Раз во сколько кадров считать обмен там, где нет ни тёплого, ни холодного. */
const LULL = 8;
/** Ведёт сцену по закону движения целиком на видеокарте. */
export class Solver {
  readonly place: GPUBuffer;
  /** Стенка, количество газа, место под пузырями – на клетку. */
  readonly room: GPUBuffer;
  /** Скорость на гранях и наполненность. */
  readonly flow: GPUBuffer;
  readonly capacity: number;
  readonly steps: number;
  /** Нужно ли вести газ по клеткам: только если ему есть отчего меняться и он не улетает в пустоту. */
  windy: boolean;
  /** Может ли здесь что-нибудь застыть. Если нет – куски не ищем. */
  freezes: boolean;
  /** Есть ли в сцене тёплое и холодное. */
  get warm(): boolean { return this.windy || this.freezes; }
  /** Сколько в клетке частиц, держащих форму, и чей это кусок. */
  readonly clump: GPUBuffer;
  count = 0;
  /** Грани частиц, держащих форму. Память под них есть, только если сцена обещала твёрдое. */
  readonly shape: GPUBuffer;
  private readonly stiff: boolean;
  hand: Hand | null = null;
  /** Держатель: какую частицу и куда ведёт. С ней едет весь её кусок. */
  hold: Grip | null = null;
  private readonly world: GPUBuffer;
  readonly motion: GPUBuffer;
  /** Смесь каждой частицы. */
  readonly mixes: GPUBuffer;
  /** Смеси клеток: тело, плёнка, крупинки. */
  readonly store: GPUBuffer;
  readonly seen: GPUBuffer;
  /** Ветер на гранях; давление ветра, плотность, место и отток газа. */
  readonly wind: GPUBuffer; readonly lift: GPUBuffer;
  private readonly tasks: Record<"speed" | "room" | "step" | "nudge" | "clumps" | "muster" | "brace" | "lean" | "sway" | "need" | "spread" | "count" | "gas" | "cells" | "wind" | "slide" | "berth" | "convey" | "rub" | "chart" | "speedTiles" | "roomTiles" | "audit", GPUBindGroup>;
  private readonly sums: GPUBuffer;
  /** Сколько вещества и тепла долили в сцену после начала. */
  private readonly given = new Array<number>(9).fill(0);
  private readonly units: { density: number; joule: number; sumKg: number; sumJoule: number; whole: number };
  /** Обмен: сколько времени не считан, за сколько считаем сейчас, сколько кадров ждал. */
  private due = 0; private lapse = 0; private idle = 0;
  /** Что стирается перед каждым шагом. */
  private readonly boards: GPUBuffer[];
  /** Номер следующего положенного куска. Больше любого номера в таблице: там их раздают заново каждый шаг. */
  private kin = BODIES + 1;
  private time = 0;
  private readonly work: GPUBuffer;
  private readonly owned: GPUBuffer[] = [];

  /** Заметно ли теплее или холоднее комнаты. */
  private differs(warmth: number): boolean { return Math.abs(warmth - this.scene.outsideWarmth) > 1; }

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly scene: Scene) {
    const { cells, size, solid, kinds, pours } = scene, poured = kinds.filter((_, k) => pours[k]! > 0);
    const nodes = (cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1);
    this.capacity = scene.capacity;
    // Частица не должна проскакивать больше двух с половиной клеток за шаг.
    this.windy = scene.outside > 0 && (scene.stove > 0 || this.differs(scene.warmth));
    const coldest = scene.outside > 0 ? Math.min(scene.warmth, scene.outsideWarmth, ...scene.heats.filter((_, i) => solid[i] === 1)) : 0;
    this.freezes = poured.some(m => m.melts > coldest);
    // Шаг не длиннее половины того, за что капиллярная волна проходит клетку (Brackbill и др., 1992): иначе натяжение раскачивает поверхность.
    const ripple = Math.sqrt(densityOf(scene) * size ** 3 / (4 * Math.PI * kinds.reduce((s, m, k) => s + pours[k]! * m.tension, 0)));
    this.steps = Math.ceil(Math.max(scene.topSpeed / 60 / (2.5 * size), 1 / 60 / (0.5 * ripple)));
    const density = densityOf(scene), whole = density * size ** 3, full = Math.max(...poured.map(m => gasHeat(m, m.boils))) + 2e5, all = whole / scene.rest * this.capacity;
    this.units = { density, whole, joule: whole * full / 2 ** 27, sumKg: all / 2 ** 30, sumJoule: all * full / 2 ** 30 };
    const storage = GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC;
    const make = (bytes: number, usage: number = storage) => {
      const b = gpu.createBuffer({ size: bytes, usage });
      this.owned.push(b);
      return b;
    };
    this.world = make(WORLD_BYTES, GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST);
    this.place = make(this.capacity * 16);
    this.motion = make(this.capacity * ROWS * 4);
    this.mixes = make(this.capacity * MIX * 4);
    this.store = make(nodes * CELL * 4); this.seen = make(nodes * 16);
    const book = make(nodes * PAGE * 4), pile = make(nodes * PILE * 4), flow = make(nodes * 16), before = make(nodes * 16), ease = make(nodes * 16);
    const press = make(nodes * 4), squeeze = make(nodes * 4), room = make(nodes * 16);
    this.boards = [book, pile]; this.room = room; this.flow = flow; const clump = this.clump = make((nodes * WIDTH + (BODIES + 1) * ROW) * 4);
    // Чем сцена заполнена с самого начала: газ там, где нет ни стенки, ни жидкости; стенки – своим веществом.
    const start = scene.start(), taken = new Set<number>();
    for (const drops of [start, ...scene.puts.map(d => d.drops)]) for (let p = 0; p < drops.length; p += 6) {
      const [i, j, k] = [0, 1, 2].map(a => Math.min(cells[a]! - 1, Math.floor(drops[p + a]! / size)));
      taken.add(i! + (cells[0] + 1) * (j! + (cells[1] + 1) * k!));
    }
    const places = new Float32Array(nodes * 4), body = new Float32Array(nodes * CELL), feel = new Float32Array(nodes * 4);
    const moles = scene.outside * 101325 * size ** 3 / (8.314 * scene.outsideWarmth);
    solid.forEach((k, i) => {
      const inside = i % (cells[0] + 1) < cells[0] && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) < cells[1] && i < (cells[0] + 1) * (cells[1] + 1) * cells[2];
      places[i * 4] = k;
      if (!inside) return;
      if (k === 1) {
        const n = scene.made[i]!, m = kinds[n]!, thick = scene.thick[n]!, base = scene.stove > 0 && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) === 0;
        const t = scene.heats[i]!, kg = m.density * size * size * thick;
        places[i * 4 + 1] = base ? scene.stove : 0; places[i * 4 + 3] = thick; feel[i * 4] = t;
        body[i * CELL + n] = kg; body[i * CELL + HEAT] = kg * denseHeat(m, t);
      } else if (!taken.has(i)) {
        scene.air.forEach((part, n) => { const kg = moles * part * kinds[n]!.molar; body[i * CELL + n] = kg; body[i * CELL + HEAT]! += kg * gasHeat(kinds[n]!, scene.outsideWarmth); });
        feel[i * 4] = scene.outsideWarmth;
      } else feel[i * 4] = scene.warmth;
    });
    // Касания нужны, только если здесь есть чему держать форму. Цепкость стенки – корень из её трения о такую же.
    const stiff = this.stiff = this.freezes || scene.stiff, shape = this.shape = make(stiff ? this.capacity * 16 : 16), touch = make(stiff ? touches(nodes, this.capacity) * 4 : 4);
    if (stiff) gpu.queue.writeBuffer(touch, 0, Float32Array.from(solid, (k, i) => k === 1 ? Math.sqrt(kinds[scene.made[i]!]!.grips) : 0));
    gpu.queue.writeBuffer(room, 0, places); gpu.queue.writeBuffer(this.store, 0, body); gpu.queue.writeBuffer(this.seen, 0, feel);
    const list = make(Math.ceil(cells[0] / 8) * Math.ceil(cells[1] / 4) * Math.ceil(cells[2] / 4) * 8);
    this.work = make(36, storage | GPUBufferUsage.INDIRECT);
    this.sums = make(HOMES * 9 * 4);
    // Газ: ветер на гранях, лёгкость граней, давление ветра.
    const wind = this.wind = make(nodes * 16), gale = make(nodes * 16), lift = this.lift = make(nodes * 16);
    // Кому какие восемь полок нужны. Порядок – номера привязок в программах.
    const task = (...b: GPUBuffer[]) => gpu.createBindGroup({ layout: pipes.layout, entries: [this.world, ...b].map((buffer, binding) => ({ binding, resource: { buffer } })) });
    const { place, motion, mixes, seen, store } = this;
    this.tasks = {
      speed: task(place, motion, clump, flow, before, ease, press, room), room: task(place, motion, clump, flow, before, ease, squeeze, room), need: task(place, motion, pile, flow, before, ease, squeeze, room),
      step: task(place, motion, seen, flow, before, mixes, press, room), nudge: task(place, motion, seen, flow, before, mixes, squeeze, room),
      sway: task(place, motion, clump, flow, before, press, seen, room), brace: task(place, motion, clump, flow, before, ease, seen, room), lean: task(place, motion, clump, press, before, mixes, seen, room),
      clumps: task(place, motion, clump, seen, touch, mixes, shape, room), muster: task(place, this.work, clump, seen, touch, mixes, shape, room),
      spread: task(place, motion, pile, flow, before, mixes, press, room), count: task(place, motion, book, flow, before, mixes, press, room),
      gas: task(book, seen, pile, flow, before, ease, press, room), rub: task(book, seen, clump, flow, before, ease, press, room), cells: task(book, seen, pile, flow, before, store, press, room),
      berth: task(book, seen, pile, flow, before, store, lift, room), wind: task(wind, seen, pile, flow, before, gale, lift, room),
      slide: task(place, motion, pile, wind, before, gale, press, room), convey: task(book, seen, gale, wind, before, store, lift, room),
      chart: task(list, this.work, pile, flow, before, ease, press, room),
      speedTiles: task(list, motion, pile, flow, before, ease, press, room), roomTiles: task(list, motion, pile, flow, before, ease, squeeze, room),
      audit: task(list, motion, this.sums, mixes, before, store, press, room),
    };
    this.add({ drops: start, warmth: scene.warmth, faces: scene.firstFaces }); for (const d of scene.puts) this.add(d); this.given.fill(0);
    if (scene.grip) this.hold = { ...scene.grip };
    this.tell(1 / 60 / this.steps);
  }

  /** Добавляет частицы: по шесть чисел, место и скорость. */
  add({ drops: data, warmth, made, faces }: Drops): void {
    const n = Math.min(data.length / 6, this.capacity - this.count);
    if (n <= 0) return;
    const place = new Float32Array(n * 4), motion = new Float32Array(n * ROWS), mixes = new Float32Array(n * MIX);
    const { kinds } = this.scene, pours = made === undefined ? this.scene.pours : kinds.map((_, k) => k === made ? 1 : 0);
    // Частицы любого вещества занимают одно место, поэтому тяжёлое весит больше, а горячее меньше.
    const kg = this.scene.size ** 3 / this.scene.rest / kinds.reduce((v, m, k) => v + pours[k]! * spanOf(m, warmth), 0), firm = kinds.some((m, k) => pours[k]! > 0 && warmth < m.melts);
    if (firm) {
      if (!this.stiff) throw new Error("Сцена не предупредила, что в ней будет твёрдое (stiff)");
      this.freezes = true; if (faces) this.gpu.queue.writeBuffer(this.shape, this.count * 16, faces, 0, n * 4);
    }
    if (this.scene.outside > 0 && this.differs(warmth)) this.windy = true;
    const heat = kg * kinds.reduce((s, m, k) => s + pours[k]! * denseHeat(m, warmth), 0);
    for (let p = 0; p < n; p++) {
      for (let c = 0; c < 3; c++) { place[p * 4 + c] = data[p * 6 + c]!; motion[p * ROWS + c * 4] = data[p * 6 + 3 + c]!; }
      pours.forEach((part, k) => { mixes[p * MIX + k] = kg * part; }); mixes[p * MIX + HEAT] = heat; mixes[p * MIX + GROWN] = firm ? 1 : 0; mixes[p * MIX + PART] = 1; if (firm) mixes[p * MIX + KIN] = -this.kin;
    }
    if (firm) this.kin++; // каждая порция твёрдого – свой кусок
    this.gpu.queue.writeBuffer(this.place, this.count * 16, place);
    this.gpu.queue.writeBuffer(this.motion, this.count * ROWS * 4, motion);
    this.gpu.queue.writeBuffer(this.mixes, this.count * MIX * 4, mixes);
    this.count += n; pours.forEach((part, k) => { this.given[k]! += kg * part * n; }); this.given[HEAT]! += heat * n;
  }

  /** Меняет воздух комнаты: дальше снаружи приходит уже такой. */
  air(warmth: number): void {
    if (this.scene.outside > 0 && this.differs(warmth)) this.windy = true;
    this.scene.outsideWarmth = warmth; this.freezes ||= this.stiff && this.scene.kinds.some((m, k) => this.scene.pours[k]! > 0 && m.melts > warmth);
  }

  /** Сверка книги: что где лежит, кг и Дж. Последняя строка – снаружи. */
  async audit(): Promise<Audit> {
    const { gpu, pipes, sums, store, units } = this, nodes = store.size / (CELL * 4), given = [...this.given];
    const out = gpu.createBuffer({ size: sums.size + 48, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder();
    e.clearBuffer(sums);
    const pass = e.beginComputePass();
    pass.setBindGroup(0, this.tasks.audit);
    [this.count, nodes].forEach((n, i) => { const g = Math.ceil(n / 64), wide = Math.max(1, Math.min(g, 1024)); pass.setPipeline(pipes.audit[i]!); pass.dispatchWorkgroups(wide, Math.ceil(g / wide)); });
    pass.end();
    e.copyBufferToBuffer(sums, 0, out, 0, sums.size); e.copyBufferToBuffer(store, (nodes - 1) * CELL * 4, out, sums.size, 48);
    gpu.queue.submit([e.finish()]); await out.mapAsync(GPUMapMode.READ);
    const raw = out.getMappedRange(), n = new Int32Array(raw, 0, HOMES * 9), beyond = new Float32Array(raw, sums.size, 9);
    const homes = Array.from({ length: HOMES }, (_, h) => Array.from({ length: 9 }, (_, k) => n[h * 9 + k]! * (k === HEAT ? units.sumJoule : units.sumKg)));
    homes.push([...beyond]); out.destroy();
    return { homes, given };
  }

  /** Записывает кусок мира длиной в part шестидесятых секунды, не больше одной. Шаг счёта от этого не растёт. */
  frame(encoder: GPUCommandEncoder, part = 1): void {
    const steps = Math.ceil(this.steps * part - 1e-6), span = part / 60;
    if (this.hold) {
      const { at, to } = this.hold, way = to.map((v, a) => v - at[a]!), step = Math.min(1, ARM * span / Math.max(Math.hypot(...way), 1e-9));
      this.hold.at = at.map((v, a) => v + way[a]! * step) as Vec3;
    }
    // Обмен идёт каждый шаг, а где всё одной температуры – раз в восемь кадров за всё прошедшее время: испарение там медленное, ответ тот же.
    this.due += span; this.lapse = this.warm ? span / steps : ++this.idle % LULL === 0 ? this.due : 0; if (this.lapse) this.due = 0;
    this.tell(span / steps, span);
    const [x, y, z] = this.scene.cells;
    const crowd = Math.ceil(this.count / 64);
    const all: Vec3 = [Math.ceil((x + 1) / 4), Math.ceil((y + 1) / 4), Math.ceil((z + 1) / 4)];
    let pass = encoder.beginComputePass();
    const run = (pipe: GPUComputePipeline, ...n: number[]) => { pass.setPipeline(pipe); pass.dispatchWorkgroups(n[0]!, n[1], n[2]); };
    const p = this.pipes;
    const listed = (pipe: GPUComputePipeline, shut: boolean) => { pass.setPipeline(pipe); pass.dispatchWorkgroupsIndirect(this.work, shut ? 12 : 0); };
    // Куски отвечают на давление внутри решения, как и запертый газ: тогда для жидкости они твёрдые сразу, а не после.
    const pieces = () => { use(tasks.lean); run(p.clumps.lean, crowd); use(tasks.brace); run(p.clumps.heed, Clumps.table); use(tasks.sway); run(p.clumps.sway, ...all); use(tasks.brace); run(p.inflow, ...all); use(tasks.speedTiles); };
    const solve = (sweeps: number, answer: GPUComputePipeline, solid: boolean) => {
      const reply = () => { for (const pipe of [p.weigh, answer, p.spread]) listed(pipe, true); };
      for (let k = 0; k < sweeps; k++) {
        for (const pipe of k < 2 ? p.gentle : p.relax) listed(pipe, false);
        if (k % REPLY === REPLY - 1) { reply(); if (solid && k + REPLY < sweeps) pieces(); }
      }
      reply();
    };
    const { tasks } = this, use = (t: GPUBindGroup) => pass.setBindGroup(0, t), enter = () => { use(tasks.cells); run(p.enter, ...all); };
    for (let s = 0; s < steps; s++) {
      // Книга и накопитель к началу шага пусты. Стирает их видеокарта сама: это вчетверо быстрее программы.
      pass.end(); for (const board of this.boards) encoder.clearBuffer(board); pass = encoder.beginComputePass();
      // Перенос: частицы и газ на сетку.
      use(tasks.spread); run(p.scatter, crowd);
      use(tasks.gas); run(p.settle, ...all); for (const q of p.level) run(q, ...all); for (const q of [p.name, p.unite, p.flatten]) run(q, ...all);
      // Частицы считаются до первой книги: в ней же уходит наружу то, что вылилось за край.
      use(tasks.count); run(p.count, crowd);
      use(tasks.cells); for (const q of [p.give, p.enter, p.tally, p.even]) run(q, ...all);
      if (!this.windy) for (const q of [p.pool, p.still, p.enter]) run(q, ...all);
      // Обмен и превращение: пишут в книгу.
      use(tasks.cells); run(p.derive, ...all); const trades = s === 0 && this.lapse > 0 || this.warm; if (trades) run(p.trade, ...all);
      // Книга.
      if (trades) enter(); if (this.windy) { run(p.cloud, ...all); run(p.enter, ...all); } run(p.grown, ...all); if (trades) { use(tasks.count); run(p.take, crowd); }
      // Движение.
      if (this.freezes) { use(tasks.clumps); run(p.clumps.stamp, crowd); use(tasks.brace); run(p.clumps.mould, ...all); }
      use(tasks.gas); run(p.swirl, ...all); use(tasks.rub); run(p.drag, ...all); run(p.edges, ...all);
      if (this.freezes) { use(tasks.brace); run(p.clumps.brace, ...all); }
      use(tasks.speed); run(p.inflow, ...all);
      use(tasks.gas); run(p.ready[0]!, ...all);
      use(tasks.chart); run(p.reset, 1); run(p.chart, Math.ceil(x / 32), Math.ceil(y / 16), Math.ceil(z / 16));
      use(tasks.speedTiles); listed(p.spread, true); solve(this.scene.sweeps, p.answer[0]!, this.freezes);
      use(tasks.speed); run(p.push, ...all); run(p.extend[this.freezes ? 0 : 1]!, ...all); run(p.slide, ...all); use(tasks.step); run(p.gather, crowd);
      if (this.freezes) { use(tasks.clumps); p.clumps.move(run, q => { pass.setPipeline(q); pass.dispatchWorkgroupsIndirect(this.work, 24); }, q => { use(tasks.muster); run(q, 1); use(tasks.clumps); }, all, crowd); }
      // Газ: вода уже знает свою скорость, для газа она движущаяся стенка. Плотности 1 : 800, ошибка порядка тысячной.
      if (this.windy) {
      use(tasks.berth); run(p.berth, ...all);
      use(tasks.wind); for (const q of [p.drift, p.gust, p.strain]) run(q, ...all);
      for (let k = 0; k < this.scene.sweeps; k++) for (const q of p.slack) run(q, ...all);
      run(p.blow, ...all); use(tasks.slide); run(p.slide, ...all);
      for (let k = 0; k < PARTS; k++) { use(tasks.wind); run(p.outrun, ...all); use(tasks.convey); run(p.convey, ...all); enter(); }
      }
      use(tasks.room); run(p.crowd, ...all); use(tasks.need); run(p.ready[1]!, ...all);
      use(tasks.roomTiles); solve(Math.ceil(this.scene.sweeps / 2), p.answer[1]!, false);
      use(tasks.room); run(p.push, ...all); run(p.extend[1]!, ...all); run(p.slide, ...all); use(tasks.nudge); run(p.shift, crowd);
    }
    pass.end();
  }

  free(): void { for (const b of this.owned) b.destroy(); }

  private tell(dt: number, span = 0): void {
    const raw = new ArrayBuffer(WORLD_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw);
    u.set([...this.scene.cells, this.count]);
    f.set([...this.scene.gravity, dt, this.scene.size, this.scene.rest, this.scene.mesh ? 1 : 0, this.hand?.radius ?? 0], 4);
    const { scene, units } = this, of = (f: (m: Substance) => number) => scene.kinds.reduce((s, m, k) => s + (scene.pours[k] ? scene.pours[k]! * f(m) : 0), 0);
    f.set([units.density, scene.outside, units.whole], 20); u[23] = scene.kinds.length;
    scene.pulls.forEach((p, i) => f.set([...p.at, p.strength], 24 + i * 4));
    f.set([of(m => m.tension), of(m => m.wets), this.time, this.warm ? 1 : 0], 40);
    if (this.hold) f.set([...this.hold.at, this.hold.who + 1], 224);
    f[44] = scene.outsideWarmth; f[45] = this.lapse; f.set(scene.air, 56 + 8 * 20); f[46] = scene.dust; f[47] = scene.gap ? 1 : 0;
    f.set([units.joule, units.sumKg, units.sumJoule, this.lapse * scene.hurry], 48);
    scene.kinds.forEach((k, i) => f.set([k.density, k.molar, k.melts, k.boils, k.fusion, k.vaporization, k.heatSolid, k.heatLiquid, k.heatGas, k.conductsSolid, k.conducts, k.conductsGas, k.swells, k.viscosity, k.loosens, 0, k.volatile ?? 1, k.packs, k.grips], 56 + i * 20));
    this.time += span;
    if (this.hand) { f.set(this.hand.at, 12); f.set(this.hand.speed, 16); f.set([...this.hand.way, this.hand.force / units.density], 52); }
    this.gpu.queue.writeBuffer(this.world, 0, raw);
  }
}

/** Готовые программы видеокарты. Собираются один раз на все сцены. */
export class Pipes {
  readonly layout: GPUBindGroupLayout;
  readonly scatter; readonly settle; readonly level: GPUComputePipeline[]; readonly swirl; readonly drag; readonly edges; readonly inflow; readonly push; readonly extend: GPUComputePipeline[]; readonly slide; readonly gather; readonly crowd; readonly shift;
  /** Разметка объёмов газа и делёж газа внутри них. */
  readonly name; readonly unite; readonly flatten; readonly give; readonly tally; readonly grown; readonly even; readonly pool; readonly still;
  /** Газ: место и плотность, перенос скорости, давление, перенос вещества, туман. */
  readonly berth; readonly drift; readonly gust; readonly strain; readonly slack: GPUComputePipeline[]; readonly blow; readonly outrun; readonly convey; readonly cloud;
  readonly ready: GPUComputePipeline[]; readonly answer: GPUComputePipeline[];
  readonly weigh; readonly spread; readonly reset; readonly chart;
  /** Обмен пишет в книгу, книга применяет к клеткам (enter) и частицам (take). */
  readonly count; readonly derive; readonly trade; readonly enter; readonly take;
  readonly audit: GPUComputePipeline[];
  readonly clumps: Clumps;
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
      compute: { module: gpu.createShaderModule({ label, code: records + layout + laws + gas + matter + change + text }), entryPoint: "main", constants },
    });
    // Полка книги у программ для частиц и пузырей третья, у программ для клеток первая.
    const line = (n: number) => `@group(0) @binding(${n}) var<storage, read_write> book: array<atomic<i32>>;\n${book}`;
    const board = pockets + line(1), cell = board + cells, grain = line(3);
    const shelf = `@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;\n@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;\n`;
    this.scatter = make("scatter", scatter); this.settle = make("settle", settle);
    this.level = [0, 1].map(twice => make("level", level, { twice })); this.swirl = make("swirl", line(1) + swirl); this.drag = make("drag", line(1) + hull + drag); this.edges = make("edges", hull + edges); this.inflow = make("inflow", inflow);
    this.push = make("push", push); this.extend = [1, 0].map(pieces => make("extend", hull + extend, { pieces })); this.slide = make("slide", slide); this.gather = make("gather", travel + inside + gather);
    this.clumps = new Clumps(make); this.crowd = make("crowd", hull + crowd); this.shift = make("shift", travel + inside + shift);
    this.name = make("name", pockets + name); this.unite = make("unite", pockets + unite); this.flatten = make("flatten", pockets + flatten);
    this.give = make("yield", cell + air + give); this.tally = make("tally", cell + air + tally); this.grown = make("grown", cell + air + grown); this.even = make("even", pockets + even);
    this.berth = make("berth", cell + air + berth);
    this.drift = make("drift", wind + drift); this.gust = make("gust", wind + gust); this.strain = make("strain", wind + strain);
    this.slack = [0, 1].map(colour => make("ease", wind + slack, { colour })); this.blow = make("blow", wind + blow); this.outrun = make("outrun", wind + outrun, { parts: PARTS });
    this.pool = make("pool", cell + pool); this.still = make("still", cell + still);
    this.convey = make("convey", line(1) + cells + convey, { parts: PARTS }); this.cloud = make("cloud", cell + cloud);
    this.enter = make("enter", cell + enter); this.derive = make("derive", cell + derive); this.trade = make("trade", cell + trade);
    this.count = make("count", grain + shelf + count); this.take = make("take", grain + shelf + take);
    this.audit = [0, 1].map(who => make("audit", cells + audit, { who }));
    const both = (n: string, text: string) => [0, 1].map(task => make(n, pockets + text, { task }));
    this.ready = both("ready", ready); this.answer = both("answer", tiles + answer);
    this.weigh = make("weigh", pockets + tiles + weigh); this.spread = make("spread", pockets + tiles + spread);
    this.reset = make("reset", reset); this.chart = make("chart", pockets + tiles + chart);
    const pair = (haste: number) => [0, 1].map(colour => make("relax", tiles + relax, { colour, haste }));
    this.gentle = pair(1.2); this.relax = pair(1.86);
  }
}
