import type { Vec3 } from "../../math/vector";

/** Откуда полка берёт тела: программа на процессоре, которая раскладывает их в своей памяти (shelf.hpp). */
export interface Laid { memory: WebAssembly.Memory; lay(): number; laid(): number; records(): number; planes(): number; rests(): number; seams(): number }
/** Чисел в записи тела и мест на полках, как в shelf.hpp. */
const ROW = 32, SLOTS = 6144, FACES = SLOTS * 14, ALIVE = 31;

/** Тела с процессора – на полки видеокарты, чтобы их нарисовать. */
export class Shelf {
  edition = 0; readonly slots = SLOTS; filled = 0;
  readonly body: GPUBuffer; readonly shape: GPUBuffer; readonly seams: GPUBuffer; readonly rests: GPUBuffer;
  private was = new Float32Array(0);
  constructor(private readonly gpu: GPUDevice) {
    const store = (size: number) => gpu.createBuffer({ size, usage: GPUBufferUsage.STORAGE | GPUBufferUsage.COPY_DST | GPUBufferUsage.COPY_SRC });
    this.body = store(SLOTS * ROW * 4); this.shape = store(FACES * 16); this.seams = store(FACES * 4); this.rests = store(SLOTS * 16);
  }
  /** Кладёт всё заново; off – где в сцене начало осей программы. Ничего не сдвинулось – картинка об этом и не узнает. */
  show(core: Laid, off: Vec3): void {
    const { gpu: { queue } } = this, n = core.lay(), many = Math.max(n, this.filled), now = new Float32Array(core.memory.buffer, core.records(), n * ROW).slice();
    if (n === this.filled && now.every((v, i) => v === this.was[i] || Number.isNaN(v))) return;
    const out = new Float32Array(many * ROW), sides = core.laid(); out.set(now); for (let k = 0; k < n; k++) for (let a = 0; a < 3; a++) out[k * ROW + a]! += off[a]!;
    queue.writeBuffer(this.body, 0, out); queue.writeBuffer(this.shape, 0, new Float32Array(core.memory.buffer, core.planes(), sides * 4)); queue.writeBuffer(this.seams, 0, new Uint32Array(core.memory.buffer, core.seams(), sides)); queue.writeBuffer(this.rests, 0, new Float32Array(core.memory.buffer, core.rests(), n * 4));
    this.filled = n; this.was = now; this.edition++;
  }
  /** Сколько тел на месте и у скольких место – уже не число. */
  health(): { firm: number; bad: number } { const u = new Uint32Array(this.was.buffer); let firm = 0, bad = 0; for (let k = 0; k < this.filled; k++) { if (Number.isNaN(this.was[k * ROW + 1]!)) bad++; else if (u[k * ROW + ALIVE]) firm++; } return { firm, bad }; }
  free(): void { for (const b of [this.body, this.shape, this.seams, this.rests]) b.destroy(); }
}
/** Собирает программу из её кода: каждый раз новую, со своей памятью. */
export async function wake<T extends Laid>(code: unknown): Promise<T> { const made = (await WebAssembly.instantiate(code as BufferSource, {})).instance.exports as unknown as T & { __wasm_call_ctors(): void }; made.__wasm_call_ctors(); return made; }
