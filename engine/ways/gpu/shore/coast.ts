import type { Vec3 } from "../../../math/vector";
import type { Firm } from "../firm";
import type { Memory } from "../memory";
import type { ShorePipes } from "./pipes";

/** Тела, вошедшие в воду, как их отдаёт процессор (cpu/soak.hpp): сколько их, записи Hulk и точки – пусто, если точки прежние. */
export interface Afloat { many: number; hulks: Float32Array<ArrayBuffer>; spread: number; points: Uint8Array<ArrayBuffer> | null }
/** Ответ видеокарты: сколько скорости вода дала телам; если в мире есть тёплое и холодное – что стало с каждой точкой и кто застыл сам (записи Stray). */
export interface Heard { hulks: Float32Array; states: Float32Array | null; strays: ArrayBuffer | null }
/** Чьи части рисуют и куда вода не должна попасть. */
export interface Parts { body: GPUBuffer; shape: GPUBuffer; seams: GPUBuffer }

/** Байт в записях тела, точки и в начале полки точек, см. shore.wgsl; сколько тел и точек помещается – как в soak.hpp и riders.hpp. */
const HULK = 192, POINT = 32, HEAD = 16, HULKS = 4095, POINTS = 65536;
/** Рассказ о тепле (told.wgsl): застывших помещается, байт на каждого, где начинаются точки и байт на точку. */
const STRAYS = 4096, STRAY = 48, STATES = HEAD + STRAYS * STRAY, STATE = 8;

/** Тела глазами воды: занимают место на сетке, получают давление и трение и едут, а с ними – частицы, по которым считается их тепло. Чего вода о них не знает – опоры и удары, – приходит с процессора вместе с ними. */
export class Coast implements Firm {
  private readonly hulks: GPUBuffer; private readonly points: GPUBuffer; private readonly told: GPUBuffer; private readonly out: GPUBuffer; private readonly doors: GPUBuffer;
  /** Полки по делам: берег, поиск выхода и выпуск воды из тел, частицы тепла, мелочь. */
  private readonly acting: GPUBindGroup; private readonly letting: GPUBindGroup; private readonly stopping: GPUBindGroup; private readonly riding: GPUBindGroup; private readonly carrying: GPUBindGroup; private readonly all: Vec3;
  private many = 0; private spread = 0; private gone = false;

  /** crowd – сколько сейчас частиц вещества. */
  constructor(private readonly gpu: GPUDevice, private readonly pipes: ShorePipes, { world, place, motion, mixes, clump, press, before, pile, room, flow, seen, book }: Memory, { body, shape, seams }: Parts, cells: Vec3, private readonly crowd: () => number) {
    const { STORAGE, COPY_SRC, COPY_DST, MAP_READ } = GPUBufferUsage, make = (size: number, usage: number) => gpu.createBuffer({ size, usage });
    this.hulks = make(HULKS * HULK, STORAGE | COPY_SRC | COPY_DST); this.points = make(HEAD + POINTS * POINT, STORAGE | COPY_DST); this.told = make(STATES + POINTS * STATE, STORAGE | COPY_SRC | COPY_DST); this.out = make(HULKS * HULK + STATES + POINTS * STATE, COPY_DST | MAP_READ);
    this.doors = make(place.size, STORAGE);
    const group = (...b: GPUBuffer[]) => gpu.createBindGroup({ layout: pipes.layout, entries: b.map((buffer, binding) => ({ binding, resource: { buffer } })) });
    this.acting = group(world, this.hulks, mixes, clump, press, before, pile, this.points, room); this.letting = group(world, this.hulks, body, clump, place, shape, seams, this.doors, room); this.stopping = group(world, this.hulks, mixes, clump, place, motion, seen, this.doors, room); this.riding = group(world, this.hulks, mixes, place, motion, this.told, press, this.points, room);
    this.carrying = group(world, this.hulks, mixes, clump, flow, seen, book, this.points, room);
    this.all = cells.map(n => Math.ceil((n + 1) / 4)) as Vec3;
  }

  /** Тела нового кадра. */
  load({ many, hulks, spread, points }: Afloat): void {
    const { queue } = this.gpu; this.many = many; this.spread = spread;
    queue.writeBuffer(this.hulks, 0, hulks); queue.writeBuffer(this.points, 0, new Uint32Array([spread, many])); if (points) queue.writeBuffer(this.points, HEAD, points);
  }
  /** Кадр записан: что стало с телами. warm – есть ли здесь тёплое и холодное. Ответ придёт, когда видеокарта его посчитает; сцену закрыли раньше – null. Запись отправляют сразу после, в той же задаче браузера. */
  async answer(encoder: GPUCommandEncoder, warm: boolean): Promise<Heard | null> {
    const { out, spread } = this, size = this.many * HULK, heat = warm ? STATES + spread * STATE : 0; if (size) encoder.copyBufferToBuffer(this.hulks, 0, out, 0, size);
    if (warm) { encoder.clearBuffer(this.told, 0, HEAD); const pass = encoder.beginComputePass(); pass.setBindGroup(0, this.riding); this.run(pass, this.pipes.strays, this.crowd()); pass.end(); encoder.copyBufferToBuffer(this.told, 0, out, size, heat); }
    await Promise.resolve(); if (size + heat) await out.mapAsync(GPUMapMode.READ, 0, size + heat); if (this.gone) return null;
    const all = size + heat ? out.getMappedRange(0, size + heat).slice(0) : new ArrayBuffer(0); if (size + heat) out.unmap();
    const strays = warm ? Math.min(new Uint32Array(all, size, 1)[0]!, STRAYS) : 0;
    return { hulks: new Float32Array(all, 0, size / 4), states: warm ? new Float32Array(all, size + STATES, spread * 2) : null, strays: strays ? all.slice(size + HEAD, size + HEAD + strays * STRAY) : null };
  }

  enter(pass: GPUComputePassEncoder): void { this.act(pass); this.each(pass, this.pipes.enter); }
  stamp(pass: GPUComputePassEncoder): void { const { pipes, all } = this; this.act(pass); pass.setPipeline(pipes.wipe); pass.dispatchWorkgroups(...all); this.run(pass, pipes.row, this.many); this.each(pass, pipes.stand); }
  lean(pass: GPUComputePassEncoder): void { this.act(pass); this.each(pass, this.pipes.lean); }
  move(pass: GPUComputePassEncoder, flows: boolean): void { const { pipes, many } = this; this.act(pass); if (flows) { this.each(pass, pipes.rub); pass.setBindGroup(0, this.carrying); this.run(pass, pipes.mote, many); this.act(pass); } else this.run(pass, pipes.row, many); this.run(pass, pipes.take, many); pass.setBindGroup(0, this.riding); this.each(pass, pipes.ride); }
  clear(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.letting); this.run(pass, this.pipes.out, this.crowd()); pass.setBindGroup(0, this.stopping); this.run(pass, this.pipes.stop, this.crowd()); this.act(pass); this.run(pass, this.pipes.bump, this.many); }
  free(): void { this.gone = true; for (const b of [this.hulks, this.points, this.told, this.out, this.doors]) b.destroy(); }

  private act(pass: GPUComputePassEncoder): void { pass.setBindGroup(0, this.acting); }
  private run(pass: GPUComputePassEncoder, pipe: GPUComputePipeline, many: number): void { pass.setPipeline(pipe); pass.dispatchWorkgroups(Math.ceil(many / 64)); }
  private each(pass: GPUComputePassEncoder, pipe: GPUComputePipeline): void { this.run(pass, pipe, this.spread); }
}
