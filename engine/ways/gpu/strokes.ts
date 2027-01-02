import { blows, loose } from "./passport";
import type { World } from "../../world/world";
import { BODIES } from "../../world/records";
import type { Firm } from "./firm";
import type { Memory } from "./memory";
import { PARTS, type Pipes } from "./pipes";
import { BIDS, ROOM, ROUNDS } from "./strand";

/** Раз во сколько проходов давления объёмы газа отвечают на напор жидкости. */
const REPLY = 4;
/** Сколько пачек нужно, чтобы обойти таблицу тел. */
const TABLE = Math.ceil(BODIES / 64);

/** Сколько раз туда и обратно обходим напряжения сыпучего: на малой модели ответ не менялся с шести проходов. */
const GRITS = 5;

/** Дела одного шага, каждое целиком: какие программы и в каком порядке. Когда какое дело нужно, решает solver. */
export class Strokes {
  private pass!: GPUComputePassEncoder;
  private readonly all: readonly [number, number, number]; private readonly tiles: readonly [number, number, number];

  constructor(private readonly pipes: Pipes, private readonly memory: Memory, private readonly world: World) {
    const [x, y, z] = world.cells;
    this.all = [Math.ceil((x + 1) / 4), Math.ceil((y + 1) / 4), Math.ceil((z + 1) / 4)]; this.tiles = [Math.ceil(x / 32), Math.ceil(y / 16), Math.ceil(z / 16)];
  }

  private use(t: GPUBindGroup): void { this.pass.setBindGroup(0, t); }
  private run(pipe: GPUComputePipeline, x: number, y?: number, z?: number): void { this.pass.setPipeline(pipe); this.pass.dispatchWorkgroups(x, y, z); }
  private over(...pipes: GPUComputePipeline[]): void { for (const p of pipes) this.run(p, ...this.all); }
  /** Запуск по списку, длину которого посчитала сама видеокарта: 0 – плитки с жидкостью, 1 – с запертым газом. */
  private listed(pipe: GPUComputePipeline, which: 0 | 1): void { this.pass.setPipeline(pipe); this.pass.dispatchWorkgroupsIndirect(this.memory.work, which * 12); }
  private enter(): void { this.use(this.memory.tasks.cells); this.over(this.pipes.enter); }

  begin(encoder: GPUCommandEncoder): void {
    // Книга и накопитель к началу шага пусты. Стирает их видеокарта сама: это вчетверо быстрее программы.
    for (const board of this.memory.boards) encoder.clearBuffer(board); this.pass = encoder.beginComputePass();
  }
  end(): void { this.pass.end(); }

  /** Перенос: частицы – на сетку, а за ними и тела. */
  spread(crowd: number, firm: Firm | null): void {
    const { pipes: p, memory: { tasks } } = this;
    this.use(tasks.spread); this.run(p.scatter, crowd); firm?.enter(this.pass); this.use(tasks.gas); this.over(p.settle, ...p.level); if (loose(this.world)) return; this.over(p.film); // тонкий слой воды держит натяжение, зёрна – трение
    this.use(tasks.slab); this.run(p.heap, crowd); this.over(...p.rise); this.run(p.slope, crowd); this.over(p.urge, p.lay);
  }

  /** Книга: связные объёмы газа, счёт вещества, а если пора (trades) – обмен и превращение. windy – меняется ли газ. */
  exchange(crowd: number, trades: boolean, windy: boolean): void {
    const { pipes: p, memory: { tasks } } = this;
    this.use(tasks.gas); this.over(p.name, p.unite, p.flatten);
    // Частицы считаются до первой книги: в ней же уходит наружу то, что вылилось за край.
    this.use(tasks.count); this.run(p.count, crowd);
    this.use(tasks.cells); this.over(p.give, p.enter, p.tally, p.even);
    if (!windy) this.over(p.pool, p.still, p.enter);
    this.over(p.derive); if (trades) this.over(p.trade, p.enter);
    if (windy) this.over(p.cloud, p.enter); this.over(p.grown);
    if (trades) { this.use(tasks.count); this.run(p.take, crowd); }
  }

  /** Давление и трение: сетка узнаёт, с какой скоростью ехать жидкости. firm – тела, rubs – сколько раз обойти грани, чтобы трение слоёв сошлось, windy – считаем ли газ: нет – он весь едет, как снаружи. */
  press(firm: Firm | null, rubs: number, windy: boolean): void {
    const { pipes: p, memory: { tasks }, world } = this;
    if (firm) { firm.stamp(this.pass); this.use(tasks.brace); this.over(p.mould); }
    if (blows(world)) { this.use(tasks.wind); if (!windy) this.over(p.steady); this.over(p.breeze); }
    this.use(tasks.gas); this.over(p.swirl); this.use(tasks.rub); this.over(p.edges);
    if (firm) { this.use(tasks.brace); this.over(p.brace); }
    this.use(tasks.chart); this.run(p.reset, 1); this.run(p.chart, ...this.tiles);
    if (firm) { firm.lean(this.pass); this.use(tasks.layers); this.run(p.heed, TABLE); this.run(p.haul[0]!, TABLE); }
    if (loose(world)) this.grit(); else this.rub(firm, rubs);
    this.use(tasks.speed); this.over(p.inflow); this.use(tasks.gas); this.over(p.ready[0]!);
    this.use(tasks.speedTiles); this.listed(p.spread, 1); this.solve(world.sweeps, p.answer[0]!, firm);
    this.use(tasks.speed); this.over(p.push); if (firm) { this.use(tasks.sway); this.over(p.part); this.use(tasks.speed); }
    this.over(p.extend[firm ? 0 : 1]!, p.slide);
  }

  /** Трение слоёв жидкости и её о тела. */
  private rub(firm: Firm | null, rubs: number): void {
    const { pipes: p, memory: { tasks } } = this; this.use(tasks.rub); this.over(p.drag); this.use(tasks.layers);
    for (let k = 0; k < rubs; k++) { for (const pipe of p.shear) this.listed(pipe, 0); if (firm) { this.listed(p.tug[0]!, 0); this.run(p.haul[1]!, TABLE); this.listed(p.tug[1]!, 0); } }
    this.over(p.drawn);
  }
  /** Трение зёрен. */
  private grit(): void {
    const { pipes: { grind, grit: [fast, there, back0, back, tell] } } = this; this.use(this.memory.tasks.grit); this.over(grind);
    for (let k = 0; k < GRITS; k++) this.over(fast!, there!, back0!, back!); this.over(tell!);
  }

  /** Частицы едут с сеткой. */
  move(crowd: number): void {
    this.string(crowd); this.use(this.memory.tasks.step); this.run(this.pipes.gather, crowd);
  }

  /** Струи: кто вышел за край – цепляется к нити; потом уравнения всех нитей разом. */
  private string(crowd: number): void {
    const { pipes: { spill, strand: [clear, enlist, weigh, tighten, equate, even, odd, advance, tell, judge] }, memory: { tasks } } = this, all = Math.ceil((ROOM + 1) / 64);
    this.use(tasks.spill); for (let k = 0; k < BIDS; k++) { this.run(spill[0]!, all); this.run(spill[1]!, crowd); this.run(spill[2]!, crowd); }
    this.use(tasks.strand); this.run(clear!, 1); this.run(enlist!, crowd); for (const pipe of [weigh, tighten, equate]) this.run(pipe!, all);
    for (let k = 0; k < ROUNDS; k++) this.run(k % 2 ? odd! : even!, all); for (const pipe of [advance, tell, judge]) this.run(pipe!, all);
  }

  /** Масло всплывает сквозь воду: книга ещё помнит, сколько чего в клетке. */
  part(crowd: number): void { this.use(this.memory.tasks.count); this.run(this.pipes.sift, crowd); }

  /** Тела едут целиком, и частицы тепла с ними. */
  carry(firm: Firm, flows: boolean): void { firm.move(this.pass, flows); }

  /** Газ: вода уже знает свою скорость, для газа она движущаяся стенка. Плотности 1 : 800, ошибка порядка тысячной. */
  blow(): void {
    const { pipes: p, memory: { tasks }, world } = this;
    this.use(tasks.berth); this.over(p.berth); this.use(tasks.wind); this.over(p.drift, p.gust, p.strain);
    for (let k = 0; k < world.sweeps; k++) this.over(...p.slack);
    this.over(p.blow); this.use(tasks.slide); this.over(p.slide);
    for (let k = 0; k < PARTS; k++) { this.use(tasks.wind); this.over(p.outrun); this.use(tasks.convey); this.over(p.convey); this.enter(); }
  }

  /** Объём: где частицы легли тесно, их раздвигает тот же решатель. */
  loosen(crowd: number, firm: Firm | null): void {
    const { pipes: p, memory: { tasks }, world } = this;
    this.use(tasks.room); this.over(p.crowd); this.use(tasks.need); this.over(p.ready[1]!);
    this.use(tasks.roomTiles); this.solve(Math.ceil(world.sweeps / 2), p.answer[1]!, null);
    this.use(tasks.room); this.over(p.push, p.extend[1]!, p.slide); this.use(tasks.nudge); this.run(p.shift, crowd);
    this.use(tasks.space); p.space.forEach((pipe, k) => this.run(pipe, k ? crowd : Math.ceil(this.memory.nodes / 64))); firm?.clear(this.pass);
  }

  /** pushed – кого давление толкает: он отвечает внутри решения, как и запертый газ, и для жидкости он твёрдый сразу, а не после. */
  private solve(sweeps: number, answer: GPUComputePipeline, pushed: Firm | null): void {
    const { pipes: p, memory: { tasks } } = this;
    const reply = () => { for (const pipe of [p.weigh, answer, p.spread]) this.listed(pipe, 1); };
    for (let k = 0; k < sweeps; k++) {
      for (const pipe of k < 2 ? p.gentle : p.relax) this.listed(pipe, 0);
      if (k % REPLY !== REPLY - 1) continue;
      reply();
      if (pushed && k + REPLY < sweeps) {
        pushed.lean(this.pass); this.use(tasks.brace); this.run(p.heed, TABLE);
        this.use(tasks.sway); this.over(p.sway); this.use(tasks.brace); this.over(p.inflow); this.use(tasks.speedTiles);
      }
    }
    reply();
  }
}
