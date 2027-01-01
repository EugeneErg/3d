import { numbersIn } from "../../math/shared";
import type { Drops } from "../../world/world";
import bead from "./bead.wgsl";

/** Сколько частиц бывает в струях разом, см. bead.wgsl, и сколько чисел в записи о частице. */
export const ROOM = numbersIn(bead)("ROOM"); const BEAD = 16, HUNG = -1;
/** Полок по числу мест, см. strand.wgsl. */
const SHELVES = 10;
/** За сколько кругов уравнение дотянется до конца самой длинной цепочки: каждый круг вдвое дальше. Чётное: ответ ложится на ту же полку. */
export const ROUNDS = Math.ceil(Math.log2(ROOM) / 2) * 2;
/** Сколько раз за шаг частицы у кромки выбирают себе нить: к одной нити за раз цепляется одна. */
export const BIDS = 4;

/** Струи: кто в них за кем. Здесь только записывают новых из крана, ведёт их видеокарта. */
export class Strand {
  readonly beads: GPUBuffer; readonly list: GPUBuffer; readonly rows: GPUBuffer;
  /** Последняя, что вышла из крана. */
  private last = -1;

  constructor(private readonly gpu: GPUDevice, make: (bytes: number) => GPUBuffer, capacity: number) { this.beads = make(capacity * BEAD * 4); this.list = make((2 * ROOM + 2) * 4); this.rows = make(SHELVES * ROOM * 16); }

  /** Частицы с номера from, n штук, выходят из крана одна за другой. */
  add(from: number, n: number, { first, every, speed, at, radius }: NonNullable<Drops["jet"]>): void {
    const raw = new ArrayBuffer(n * BEAD * 4), f = new Float32Array(raw), i = new Int32Array(raw);
    for (let k = 0; k < n; k++) { const wait = first + k * every, o = k * BEAD; i[o] = k + 1 < n ? from + k + 2 : HUNG; i[o + 1] = k ? from + k : this.last + 1; f.set([-wait * speed, speed, -wait, speed, ...at, radius], o + 4); }
    this.gpu.queue.writeBuffer(this.beads, from * BEAD * 4, raw); if (this.last >= 0) this.gpu.queue.writeBuffer(this.beads, this.last * BEAD * 4, new Int32Array([from + 1])); this.last = from + n - 1;
  }
}
