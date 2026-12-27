import layout from "../../world/layout.wgsl";
import laws from "../../laws/motion.wgsl";
import gas from "../../laws/gas.wgsl";
import change from "../../laws/change.wgsl";
import warm from "./warm.wgsl";
import mean from "./mean.wgsl";
import trade from "./change.wgsl";
import trickle from "./trickle.wgsl";
import drip from "./drip.wgsl";
import cool from "./cool.wgsl";
import bubbles from "./bubbles.wgsl";
import grow from "./grow.wgsl";
import meet from "./meet.wgsl";
import merge from "./merge.wgsl";
import gain from "./gain.wgsl";
import stamp from "./stamp.wgsl";
import bank from "./bank.wgsl";
import pockets from "./pockets.wgsl";
import name from "./name.wgsl";
import unite from "./unite.wgsl";
import flatten from "./flatten.wgsl";
import bubble from "./bubble.wgsl";
import tally from "./tally.wgsl";
import share from "./share.wgsl";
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
import level from "./level.wgsl";
import edges from "./edges.wgsl";
import inflow from "./inflow.wgsl";
import relax from "./relax.wgsl";
import push from "./push.wgsl";
import gather from "./gather.wgsl";
import travel from "./travel.wgsl";
import crowd from "./crowd.wgsl";
import shift from "./shift.wgsl";
import type { Scene, Vec3 } from "../../world/scene";

export interface Hand { at: Vec3; speed: Vec3; radius: number }

const WORLD_BYTES = 240;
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
  private readonly motion: GPUBuffer;
  /** Теплота килограмма и масса каждой частицы. */
  readonly stuff: GPUBuffer;
  /** Две задачи одному решателю: какой быть скорости и куда раздвинуть частицы. */
  private readonly speedTask: GPUBindGroup;
  private readonly roomTask: GPUBindGroup;
  /** Частицы с их теплом; газ вместо скоростей частиц. */
  private readonly stuffTask: GPUBindGroup;
  private readonly gasTask: GPUBindGroup;
  private readonly bubbleTask: GPUBindGroup;
  readonly bubbles: GPUBuffer;
  /** Газ в клетках: чужой, свой пар. */
  readonly gases: GPUBuffer;
  private time = 0;
  /** То же, но вместо частиц подложен список плиток. */
  private readonly chartTask: GPUBindGroup;
  private readonly speedTiles: GPUBindGroup;
  private readonly roomTiles: GPUBindGroup;
  private readonly work: GPUBuffer;
  private readonly owned: GPUBuffer[] = [];

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly scene: Scene) {
    const { cells, size, solid } = scene;
    const nodes = (cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1);
    // Запас частиц под росу: мест для заявок хватает на три частицы с клетки.
    this.spares = scene.chill > 0 ? Math.min(nodes * 3, 12_000) : 0;
    this.capacity = scene.capacity + this.spares;
    // Частица не должна проскакивать больше двух с половиной клеток за шаг.
    this.steps = Math.ceil(scene.topSpeed / 60 / (2.5 * size));
    const storage = GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC;
    const make = (bytes: number, usage: number = storage) => {
      const b = gpu.createBuffer({ size: bytes, usage });
      this.owned.push(b);
      return b;
    };
    this.world = make(WORLD_BYTES, GPUBufferUsage.UNIFORM | GPUBufferUsage.COPY_DST);
    this.place = make(this.capacity * 16);
    this.motion = make(this.capacity * 48);
    this.stuff = make(this.capacity * 16);
    const gases = this.gases = make(nodes * 16);
    const pile = make(nodes * 96), flow = make(nodes * 16), before = make(nodes * 16), ease = make(nodes * 16);
    const press = make(nodes * 4), squeeze = make(nodes * 4), walls = make(nodes * 16);
    this.room = walls; this.flow = flow;
    // Газ лежит там, где нет ни стенки, ни жидкости.
    const start = scene.start(), taken = new Set<number>();
    for (let p = 0; p < start.length; p += 6) {
      const [i, j, k] = [0, 1, 2].map(a => Math.min(cells[a]! - 1, Math.floor(start[p + a]! / size)));
      taken.add(i! + (cells[0] + 1) * (j! + (cells[1] + 1) * k!));
    }
    gpu.queue.writeBuffer(walls, 0, new Float32Array(Array.from(solid, (k, i) => [k, k === 1 || taken.has(i) ? 0 : scene.outside, 0, 0]).flat()));
    const thin = scene.outside * 300 / scene.outsideWarmth;
    gpu.queue.writeBuffer(gases, 0, new Float32Array(Array.from(solid, (k, i) =>
      k === 1 || taken.has(i) ? [0, 0, 0, 0] : [thin * (1 - scene.outsideVapour), thin * scene.outsideVapour, 0, 0]).flat()));
    if (scene.stove) gpu.queue.writeBuffer(walls, 0, new Float32Array(Array.from(solid, (k, i) =>
      [k, k === 1 || taken.has(i) ? 0 : scene.outside, 0, k === 1 && Math.floor(i / (cells[0] + 1)) % (cells[1] + 1) === 0 ? scene.stove : 0]).flat()));
    const list = make(Math.ceil(cells[0] / 8) * Math.ceil(cells[1] / 4) * Math.ceil(cells[2] / 4) * 8);
    this.work = make(24, storage | GPUBufferUsage.INDIRECT);
    const task = (answer: GPUBuffer, first = this.place, second = this.motion, sixth = ease) => gpu.createBindGroup({
      layout: pipes.layout,
      entries: [this.world, first, second, pile, flow, before, sixth, answer, walls].map((buffer, binding) => ({ binding, resource: { buffer } })),
    });
    this.speedTask = task(press); this.roomTask = task(squeeze);
    this.stuffTask = task(press, this.place, this.motion, this.stuff); this.gasTask = task(press, this.place, gases);
    // Ямки на стенках, где рождаются пузыри.
    const pits = make(Math.max(1, scene.sites.length) * 32), tray = make((MANY + 1) * 32);
    gpu.queue.writeBuffer(pits, 0, new Float32Array(scene.sites.flatMap(p => [...p.at, p.need, ...p.normal, p.watts])));
    this.bubbles = make(MANY * 48);
    this.bubbleTask = task(press, this.bubbles, tray, pits);
    this.chartTask = task(press, list, this.work); this.speedTiles = task(press, list); this.roomTiles = task(squeeze, list);
    this.add(start);
    if (this.spares) {
      this.gpu.queue.writeBuffer(this.place, this.count * 16, new Float32Array(Array.from({ length: this.spares * 4 }, (_, i) => i % 4 === 1 ? -1000 : 0)));
      this.count += this.spares;
    }
  }

  /** Добавляет частицы: по шесть чисел, место и скорость. */
  add(data: Float32Array): void {
    const n = Math.min(data.length / 6, this.capacity - this.count);
    if (n <= 0) return;
    const place = new Float32Array(n * 4), motion = new Float32Array(n * 12);
    for (let p = 0; p < n; p++) for (let c = 0; c < 3; c++) {
      place[p * 4 + c] = data[p * 6 + c]!;
      motion[p * 12 + c * 4] = data[p * 6 + 3 + c]!;
    }
    this.gpu.queue.writeBuffer(this.place, this.count * 16, place);
    this.gpu.queue.writeBuffer(this.motion, this.count * 48, motion);
    const s = this.scene.substance, t = this.scene.warmth;
    const heat = t < s.melts ? (t - s.melts) * s.heatSolid : s.fusion + (t - s.melts) * s.heatLiquid;
    this.gpu.queue.writeBuffer(this.stuff, this.count * 16, new Float32Array(Array.from({ length: n * 4 }, (_, i) => [heat, 1, 0, 0][i % 4]!)));
    this.count += n;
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
    for (let s = 0; s < this.steps; s++) {
      pass.setBindGroup(0, this.stuffTask);
      run(p.scatter, crowd);
      pass.setBindGroup(0, this.gasTask);
      run(p.settle, ...all);
      for (const pipe of p.gas) run(pipe, ...all);
      pass.setBindGroup(0, this.stuffTask);
      run(p.warm, crowd);
      pass.setBindGroup(0, this.gasTask);
      run(p.mean, ...all); run(p.trade, ...all);
      if (this.scene.sites.length) {
        pass.setBindGroup(0, this.bubbleTask);
        for (const pipe of p.bubble) run(pipe, MANY / 64);
        pass.setBindGroup(0, this.gasTask);
        run(p.bank, ...all);
      }
      pass.setBindGroup(0, this.stuffTask);
      run(p.cool, crowd);
      if (this.spares) { run(p.trickle, ...all); run(p.drip, ...all); }
      pass.setBindGroup(0, this.gasTask);
      run(p.level, ...all); run(p.edges, ...all);
      pass.setBindGroup(0, this.speedTask);
      run(p.inflow, ...all); run(p.ready[0]!, ...all);
      pass.setBindGroup(0, this.chartTask);
      run(p.reset, 1); run(p.chart, Math.ceil(x / 32), Math.ceil(y / 16), Math.ceil(z / 16));
      pass.setBindGroup(0, this.speedTiles);
      listed(p.spread, true); solve(this.scene.sweeps, p.answer[0]!);
      pass.setBindGroup(0, this.speedTask);
      run(p.push, ...all); run(p.gather, crowd);
      pass.setBindGroup(0, this.roomTask);
      run(p.crowd, ...all); run(p.ready[1]!, ...all);
      pass.setBindGroup(0, this.roomTiles);
      solve(Math.ceil(this.scene.sweeps / 2), p.answer[1]!);
      pass.setBindGroup(0, this.roomTask);
      run(p.push, ...all); run(p.shift, crowd); run(p.clean, ...all);
    }
    pass.end();
  }

  free(): void { for (const b of this.owned) b.destroy(); }

  private tell(dt: number): void {
    const raw = new ArrayBuffer(WORLD_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw);
    u.set([...this.scene.cells, this.count]);
    f.set([...this.scene.gravity, dt, this.scene.size, this.scene.rest, this.scene.mesh ? 1 : 0, this.hand?.radius ?? 0], 4);
    f.set([this.scene.substance.density, this.scene.outside], 20);
    this.scene.pulls.forEach((p, i) => f.set([...p.at, p.strength], 24 + i * 4));
    const m = this.scene.substance;
    f.set([m.melts, m.boils, m.fusion, m.vaporization, m.heatSolid, m.heatLiquid, m.heatGas, m.conducts, m.molar, m.swells, this.scene.outsideWarmth, this.scene.outsideVapour, m.tension, m.wets, this.time], 40);
    u[55] = this.scene.sites.length; f[56] = this.scene.chill; u[57] = this.spares; f[58] = this.scene.gap ? 1 : 0;
    this.time += 1 / 60;
    if (this.hand) { f.set(this.hand.at, 12); f.set(this.hand.speed, 16); }
    this.gpu.queue.writeBuffer(this.world, 0, raw);
  }
}

/** Готовые программы видеокарты. Собираются один раз на все сцены. */
export class Pipes {
  readonly layout: GPUBindGroupLayout;
  readonly scatter; readonly settle; readonly level; readonly edges; readonly inflow; readonly push; readonly gather; readonly crowd; readonly shift;
  /** Разметить объёмы газа, перенести пузыри, поделить газ. */
  readonly gas: GPUComputePipeline[];
  readonly ready: GPUComputePipeline[]; readonly answer: GPUComputePipeline[];
  readonly weigh; readonly spread; readonly clean; readonly reset; readonly chart;
  readonly warm; readonly mean; readonly trade; readonly cool; readonly drip; readonly trickle; readonly bank;
  /** Пузыри: вырасти, встретиться, слиться, занять место. */
  readonly bubble: GPUComputePipeline[];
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
      compute: { module: gpu.createShaderModule({ label, code: layout + laws + gas + change + text }), entryPoint: "main", constants },
    });
    this.scatter = make("scatter", scatter); this.settle = make("settle", settle);
    this.level = make("level", level); this.edges = make("edges", edges); this.inflow = make("inflow", inflow);
    this.push = make("push", push); this.gather = make("gather", travel + gather);
    this.crowd = make("crowd", crowd); this.shift = make("shift", travel + shift);
    this.gas = Object.entries({ name, unite, flatten, bubble, tally, share }).map(([n, text]) => make(n, pockets + text));
    this.warm = make("warm", warm); this.cool = make("cool", cool); this.drip = make("drip", drip); this.trickle = make("trickle", trickle);
    this.mean = make("mean", pockets + mean); this.trade = make("trade", pockets + trade);
    this.bank = make("bank", pockets + bank);
    this.bubble = Object.entries({ grow, meet, merge, gain, stamp }).map(([n, text]) => make(n, bubbles + text));
    const both = (n: string, text: string) => [0, 1].map(task => make(n, pockets + text, { task }));
    this.ready = both("ready", ready); this.answer = both("answer", tiles + answer);
    this.weigh = make("weigh", pockets + tiles + weigh); this.spread = make("spread", pockets + tiles + spread);
    this.reset = make("reset", reset); this.chart = make("chart", pockets + tiles + chart); this.clean = make("clean", clean);
    const pair = (haste: number) => [0, 1].map(colour => make("relax", tiles + relax, { colour, haste }));
    this.gentle = pair(1.2); this.relax = pair(1.86);
  }
}
