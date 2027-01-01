import type { Drops } from "../../world/world";

/** Сколько частиц помнит цепочка и сколько чисел перед ними. Из крана сцены в воздухе их бывает до полутысячи. */
const ROOM = 2048, HEAD = 4, BEAD = 4;
/** Полок по числу мест: уравнения дважды, связи, нагрузки, форма – см. strand.wgsl. */
const SHELVES = 5;

/** Сплошная струя: какие частицы идут друг за другом. Здесь только записывают новые, ведёт их видеокарта. */
export class Strand {
  readonly line: GPUBuffer; readonly rows: GPUBuffer;
  private last = 0;

  constructor(private readonly gpu: GPUDevice, make: (bytes: number) => GPUBuffer) { this.line = make((HEAD + ROOM * BEAD) * 4); this.rows = make(SHELVES * ROOM * 16); }

  /** Лилось ли здесь хоть что-нибудь. */
  get used(): boolean { return this.last > 0; }

  /** Частицы с номера from, n штук, выходят из крана одна за другой. */
  add(from: number, n: number, { first, every, speed }: NonNullable<Drops["jet"]>): void {
    for (let k = 0; k < n; k++) {
      const raw = new ArrayBuffer(BEAD * 4), wait = first + k * every; new Uint32Array(raw)[0] = from + k; new Float32Array(raw).set([-wait * speed, speed, -wait], 1);
      this.gpu.queue.writeBuffer(this.line, (HEAD + (this.last + k) % ROOM * BEAD) * 4, raw);
    }
    this.last += n; this.gpu.queue.writeBuffer(this.line, 4, new Uint32Array([this.last])); this.gpu.queue.writeBuffer(this.line, 8, new Float32Array([speed]));
  }
}
