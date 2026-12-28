import { BODIES, MIX } from "../../world/records";
import type { Drops, Grip, Hand, World } from "../../world/world";
import type { Vec3 } from "../../math/vector";
import { audit, type Audit } from "./auditor";
import { Clumps } from "./clumps";
import { Memory } from "./memory";
import { parcel, ROWS } from "./parcel";
import { passport } from "./passport";
import { PARTS, type Pipes } from "./pipes";
import { differs, setsAlone, stepsOf, unitsOf, type Units } from "./units";

/** Раз во сколько проходов давления объёмы газа отвечают на напор жидкости. */
const REPLY = 4;
/** Как быстро держатель ведёт кусок, м/с. */
const ARM = 0.15;
/** Раз во сколько кадров считать обмен там, где нет ни тёплого, ни холодного. */
const LULL = 8;

/** Ведёт мир во времени: в каком порядке что считать. Память, единицы и сверка – в своих файлах. */
export class Solver {
  readonly memory: Memory;
  readonly steps: number;
  /** Нужно ли вести газ по клеткам: только если ему есть отчего меняться и он не улетает в пустоту. */
  windy: boolean;
  /** Может ли здесь что-нибудь застыть. Если нет – куски не ищем. */
  freezes: boolean;
  count = 0;
  hand: Hand | null = null;
  /** Держатель: какую частицу и куда ведёт. С ней едет весь её кусок. */
  hold: Grip | null = null;
  private readonly units: Units;
  /** Сколько вещества и тепла долили в сцену после начала. */
  private readonly given = new Array<number>(9).fill(0);
  /** Обмен: сколько времени не считан, за сколько считаем сейчас, сколько кадров ждал. */
  private due = 0; private lapse = 0; private idle = 0;
  /** Номер следующего положенного куска. Больше любого номера в таблице: там их раздают заново каждый шаг. */
  private kin = BODIES + 1;
  private time = 0;

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly world: World) {
    this.units = unitsOf(world); this.steps = stepsOf(world);
    this.windy = world.outside > 0 && world.stove > 0 || differs(world, world.warmth); this.freezes = setsAlone(world);
    this.memory = new Memory(gpu, pipes.layout, world, this.stiff);
    this.add({ drops: world.start(), warmth: world.warmth }); for (const d of world.puts) this.add(d); this.given.fill(0);
    if (world.grip) this.hold = { ...world.grip };
    this.tell(1 / 60 / this.steps);
  }

  /** Есть ли в сцене тёплое и холодное. */
  get warm(): boolean { return this.windy || this.freezes; }
  /** Есть ли здесь чему держать форму. */
  private get stiff(): boolean { return this.freezes || this.world.lumps.length > 0; }

  /** Добавляет вещество. Не поместится – войдёт сколько есть места. */
  add(more: Drops): void {
    const { world, gpu, memory } = this, n = Math.min(more.drops.length / 6, world.capacity - this.count);
    if (n <= 0) return;
    const p = parcel(more, n, world, this.kin);
    if (p.firm) {
      if (!this.stiff) throw new Error("Сцена не предупредила, что в ней будут куски (lumps)");
      this.kin++; this.freezes = true; if (more.faces) gpu.queue.writeBuffer(memory.shape, this.count * 16, more.faces, 0, n * 4);
    }
    if (differs(world, more.warmth)) this.windy = true;
    gpu.queue.writeBuffer(memory.place, this.count * 16, p.place); gpu.queue.writeBuffer(memory.motion, this.count * ROWS * 4, p.motion); gpu.queue.writeBuffer(memory.mixes, this.count * MIX * 4, p.mixes);
    this.count += n; p.holds.forEach((v, k) => { this.given[k]! += v; });
  }

  /** Меняет воздух комнаты: дальше снаружи приходит уже такой. */
  air(warmth: number): void {
    const { world } = this; if (differs(world, warmth)) this.windy = true;
    world.outsideWarmth = warmth; this.freezes ||= this.stiff && world.kinds.some((m, k) => world.pours[k]! > 0 && m.melts > warmth);
  }

  audit(): Promise<Audit> { return audit(this.gpu, this.pipes, this.memory, this.units, this.count, this.given); }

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
    const [x, y, z] = this.world.cells;
    const crowd = Math.ceil(this.count / 64);
    const all: Vec3 = [Math.ceil((x + 1) / 4), Math.ceil((y + 1) / 4), Math.ceil((z + 1) / 4)];
    let pass = encoder.beginComputePass();
    const run = (pipe: GPUComputePipeline, ...n: number[]) => { pass.setPipeline(pipe); pass.dispatchWorkgroups(n[0]!, n[1], n[2]); };
    const p = this.pipes, { tasks, work, boards } = this.memory;
    const listed = (pipe: GPUComputePipeline, shut: boolean) => { pass.setPipeline(pipe); pass.dispatchWorkgroupsIndirect(work, shut ? 12 : 0); };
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
    const use = (t: GPUBindGroup) => pass.setBindGroup(0, t), enter = () => { use(tasks.cells); run(p.enter, ...all); };
    for (let s = 0; s < steps; s++) {
      // Книга и накопитель к началу шага пусты. Стирает их видеокарта сама: это вчетверо быстрее программы.
      pass.end(); for (const board of boards) encoder.clearBuffer(board); pass = encoder.beginComputePass();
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
      use(tasks.speedTiles); listed(p.spread, true); solve(this.world.sweeps, p.answer[0]!, this.freezes);
      use(tasks.speed); run(p.push, ...all); run(p.extend[this.freezes ? 0 : 1]!, ...all); run(p.slide, ...all); use(tasks.step); run(p.gather, crowd);
      if (this.freezes) { use(tasks.clumps); p.clumps.move(run, q => { pass.setPipeline(q); pass.dispatchWorkgroupsIndirect(work, 24); }, q => { use(tasks.muster); run(q, 1); use(tasks.clumps); }, all, crowd); }
      // Газ: вода уже знает свою скорость, для газа она движущаяся стенка. Плотности 1 : 800, ошибка порядка тысячной.
      if (this.windy) {
      use(tasks.berth); run(p.berth, ...all);
      use(tasks.wind); for (const q of [p.drift, p.gust, p.strain]) run(q, ...all);
      for (let k = 0; k < this.world.sweeps; k++) for (const q of p.slack) run(q, ...all);
      run(p.blow, ...all); use(tasks.slide); run(p.slide, ...all);
      for (let k = 0; k < PARTS; k++) { use(tasks.wind); run(p.outrun, ...all); use(tasks.convey); run(p.convey, ...all); enter(); }
      }
      use(tasks.room); run(p.crowd, ...all); use(tasks.need); run(p.ready[1]!, ...all);
      use(tasks.roomTiles); solve(Math.ceil(this.world.sweeps / 2), p.answer[1]!, false);
      use(tasks.room); run(p.push, ...all); run(p.extend[1]!, ...all); run(p.slide, ...all); use(tasks.nudge); run(p.shift, crowd);
    }
    pass.end();
  }

  free(): void { this.memory.free(); }

  private tell(dt: number, span = 0): void {
    const { time, count, warm, hand, hold, lapse } = this;
    this.gpu.queue.writeBuffer(this.memory.world, 0, passport(this.world, this.units, { dt, lapse, time, count, warm, hand, hold, homes: this.memory.homes })); this.time += span;
  }
}
