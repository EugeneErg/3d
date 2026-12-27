import layout from "../../world/layout.wgsl";
import laws from "../../laws/motion.wgsl";
import scatter from "./scatter.wgsl";
import settle from "./settle.wgsl";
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

const WORLD_BYTES = 80;

/** Ведёт сцену по закону движения целиком на видеокарте. */
export class Solver {
  readonly place: GPUBuffer;
  readonly capacity: number;
  readonly steps: number;
  count = 0;
  hand: Hand | null = null;
  private readonly world: GPUBuffer;
  private readonly motion: GPUBuffer;
  /** Две задачи одному решателю: какой быть скорости и куда раздвинуть частицы. */
  private readonly speedTask: GPUBindGroup;
  private readonly roomTask: GPUBindGroup;
  private readonly owned: GPUBuffer[] = [];

  constructor(private readonly gpu: GPUDevice, private readonly pipes: Pipes, readonly scene: Scene) {
    const { cells, size, solid } = scene;
    const nodes = (cells[0] + 1) * (cells[1] + 1) * (cells[2] + 1);
    this.capacity = scene.capacity;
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
    const pile = make(nodes * 32), flow = make(nodes * 16), before = make(nodes * 16), ease = make(nodes * 16);
    const press = make(nodes * 4), squeeze = make(nodes * 4), walls = make(nodes * 4);
    gpu.queue.writeBuffer(walls, 0, solid);
    const task = (answer: GPUBuffer) => gpu.createBindGroup({
      layout: pipes.layout,
      entries: [this.world, this.place, this.motion, pile, flow, before, ease, answer, walls].map((buffer, binding) => ({ binding, resource: { buffer } })),
    });
    this.speedTask = task(press); this.roomTask = task(squeeze);
    this.add(scene.start());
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
    this.count += n;
  }

  /** Записывает один кадр мира, 1/60 секунды. */
  frame(encoder: GPUCommandEncoder): void {
    this.tell(1 / 60 / this.steps);
    const [x, y, z] = this.scene.cells;
    const crowd = Math.ceil(this.count / 64);
    const all: Vec3 = [Math.ceil((x + 1) / 4), Math.ceil((y + 1) / 4), Math.ceil((z + 1) / 4)];
    const half: Vec3 = [Math.ceil((x + 1) / 8), Math.ceil(y / 4), Math.ceil(z / 4)];
    const pass = encoder.beginComputePass();
    const run = (pipe: GPUComputePipeline, ...n: number[]) => { pass.setPipeline(pipe); pass.dispatchWorkgroups(n[0]!, n[1], n[2]); };
    const p = this.pipes;
    const solve = (sweeps: number) => { for (let k = 0; k < sweeps; k++) for (const pipe of k < 2 ? p.gentle : p.relax) run(pipe, ...half); };
    for (let s = 0; s < this.steps; s++) {
      pass.setBindGroup(0, this.speedTask);
      run(p.scatter, crowd);
      run(p.settle, ...all); run(p.edges, ...all); run(p.inflow, ...all);
      solve(this.scene.sweeps);
      run(p.push, ...all); run(p.gather, crowd);
      pass.setBindGroup(0, this.roomTask);
      run(p.crowd, ...all); solve(Math.ceil(this.scene.sweeps / 2)); run(p.push, ...all); run(p.shift, crowd);
    }
    pass.end();
  }

  free(): void { for (const b of this.owned) b.destroy(); }

  private tell(dt: number): void {
    const raw = new ArrayBuffer(WORLD_BYTES), f = new Float32Array(raw), u = new Uint32Array(raw);
    u.set([...this.scene.cells, this.count]);
    f.set([...this.scene.gravity, dt, this.scene.size, this.scene.rest, 0.95, this.hand?.radius ?? 0], 4);
    if (this.hand) { f.set(this.hand.at, 12); f.set(this.hand.speed, 16); }
    this.gpu.queue.writeBuffer(this.world, 0, raw);
  }
}

/** Готовые программы видеокарты. Собираются один раз на все сцены. */
export class Pipes {
  readonly layout: GPUBindGroupLayout;
  readonly scatter; readonly settle; readonly edges; readonly inflow; readonly push; readonly gather; readonly crowd; readonly shift;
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
      compute: { module: gpu.createShaderModule({ label, code: layout + laws + text }), entryPoint: "main", constants },
    });
    this.scatter = make("scatter", scatter); this.settle = make("settle", settle);
    this.edges = make("edges", edges); this.inflow = make("inflow", inflow);
    this.push = make("push", push); this.gather = make("gather", travel + gather);
    this.crowd = make("crowd", crowd); this.shift = make("shift", travel + shift);
    const pair = (haste: number) => [0, 1].map(colour => make("relax", relax, { colour, haste }));
    this.gentle = pair(1.2); this.relax = pair(1.86);
  }
}
