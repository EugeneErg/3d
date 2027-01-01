import type { Vec3 } from "../../../math/vector";
import type { Firm } from "../firm";
import type { Memory } from "../memory";
import type { ShorePipes } from "./pipes";

/** Тела, вошедшие в воду, как их отдаёт процессор (cpu/soak.hpp): сколько их, записи Hulk и точки – пусто, если точки прежние. */
export interface Afloat { many: number; hulks: Float32Array; spread: number; points: Uint8Array | null }
/** Чьи части рисуют и куда вода не должна попасть. */
export interface Parts { body: GPUBuffer; shape: GPUBuffer; seams: GPUBuffer }

/** Байт в записях тела, точки и в начале полки точек, см. shore.wgsl; сколько тел и точек помещается – как в soak.hpp. */
const HULK = 192, POINT = 32, HEAD = 16, HULKS = 4095, POINTS = 65536;

/** Тела глазами воды: занимают место на сетке, получают давление и трение и едут. Чего вода о них не знает – опоры и удары, – приходит с процессора вместе с ними. */
export class Coast implements Firm {
  readonly apart = true;
  private readonly hulks: GPUBuffer; private readonly points: GPUBuffer; private readonly out: GPUBuffer;
  private readonly acting: GPUBindGroup; private readonly letting: GPUBindGroup; private readonly all: Vec3;
  private many = 0; private spread = 0; private told = false; private gone = false;

  /** crowd – сколько сейчас частиц воды. */
  constructor(private readonly gpu: GPUDevice, private readonly pipes: ShorePipes, { world, place, clump, press, before, pile, room }: Memory, { body, shape, seams }: Parts, cells: Vec3, private readonly crowd: () => number) {
    const { STORAGE, COPY_SRC, COPY_DST, MAP_READ } = GPUBufferUsage;
    this.hulks = gpu.createBuffer({ size: HULKS * HULK, usage: STORAGE | COPY_SRC | COPY_DST }); this.points = gpu.createBuffer({ size: HEAD + POINTS * POINT, usage: STORAGE | COPY_DST }); this.out = gpu.createBuffer({ size: HULKS * HULK, usage: COPY_DST | MAP_READ });
    const group = (...b: GPUBuffer[]) => gpu.createBindGroup({ layout: pipes.layout, entries: b.map((buffer, binding) => ({ binding, resource: { buffer } })) });
    this.acting = group(world, this.hulks, body, clump, press, before, pile, this.points, room); this.letting = group(world, this.hulks, body, clump, place, shape, seams, this.points, room); this.all = cells.map(n => Math.ceil((n + 1) / 4)) as Vec3;
  }

  /** Тела нового кадра. */
  load({ many, hulks, spread, points }: Afloat): void {
    const { queue } = this.gpu; this.many = many; this.spread = spread; this.told = false;
    queue.writeBuffer(this.hulks, 0, hulks as Float32Array<ArrayBuffer>); queue.writeBuffer(this.points, 0, new Uint32Array([spread, many])); if (points) queue.writeBuffer(this.points, HEAD, points as Uint8Array<ArrayBuffer>);
  }
  /** Кадр записан: сколько скорости вода дала телам. Ответ придёт, когда видеокарта его посчитает; вода стояла – null. Запись отправляют сразу после, в той же задаче браузера. */
  async answer(encoder: GPUCommandEncoder): Promise<Float32Array | null> {
    if (!this.told || !this.many) return null; const size = this.many * HULK; encoder.copyBufferToBuffer(this.hulks, 0, this.out, 0, size);
    await Promise.resolve(); await this.out.mapAsync(GPUMapMode.READ, 0, size); if (this.gone) return null;
    const heard = new Float32Array(this.out.getMappedRange(0, size).slice(0)); this.out.unmap(); return heard;
  }

  enter(pass: GPUComputePassEncoder): void { this.act(pass); this.each(pass, this.pipes.enter); }
  stamp(pass: GPUComputePassEncoder): void { const { pipes, all } = this; this.act(pass); pass.setPipeline(pipes.wipe); pass.dispatchWorkgroups(...all); this.run(pass, pipes.row, this.many); this.each(pass, pipes.stand); }
  lean(pass: GPUComputePassEncoder): void { this.act(pass); this.each(pass, this.pipes.lean); }
  move(pass: GPUComputePassEncoder, flows: boolean): void { if (!flows) return; this.told = true; this.act(pass); this.each(pass, this.pipes.rub); this.run(pass, this.pipes.take, this.many); }
  clear(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.letting); this.run(pass, this.pipes.out, this.crowd()); }
  free(): void { this.gone = true; for (const b of [this.hulks, this.points, this.out]) b.destroy(); }

  private act(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.acting); }
  private run(pass: GPUComputePassEncoder, pipe: GPUComputePipeline, many: number): void { pass.setPipeline(pipe); pass.dispatchWorkgroups(Math.ceil(many / 64)); }
  private each(pass: GPUComputePassEncoder, pipe: GPUComputePipeline): void { this.run(pass, pipe, this.spread); }
}
