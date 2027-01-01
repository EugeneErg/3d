/** Что насчитала видеокарта: сколько частиц течёт, как быстра самая быстрая, м/с, какая вязкость на плотность у самой густой, м²/с, на каком кадре спросили и сколько кадров с тех пор прошло. */
export interface Tally { flowing: number; fastest: number; thickest: number; asked: number; age: number }

/** Как быстро может ехать самое быстрое сейчас: пока ответ шёл, всё могло разогнаться, но не быстрее, чем падая с ускорением pull. */
export const fastestNow = ({ fastest, age }: Tally, pull: number): number => fastest + pull * (age + 1) / 60;

/** Уснул ли мир: столько ответов переписи подряд никто не двигался быстрее still, м/с. Считаем ответы, а не кадры: пока ответа нет, спать рано. */
export class Calm {
  private quiet = 0; private heard = 0;
  constructor(private readonly still: number) {}
  /** Кто-то вмешался. */
  wake(): void { this.quiet = 0; }
  /** Пришла ли тишина. busy – есть дела, при которых спать нельзя, даже если всё стоит. */
  asleep({ fastest, asked }: Tally, busy = false): boolean {
    if (busy || fastest > this.still) this.quiet = 0; else if (asked > this.heard) this.quiet++;
    this.heard = asked; return this.quiet > DOZE;
  }
}
const DOZE = 10;

/** Сколько байт в ответе: три числа, см. census.wgsl. Память под него заводят хозяева переписи, и размер у всех один. */
export const TALLY_BYTES = 12;

/** Перепись населения мира. Видеокарта считает, ответ приходит через кадр-другой: ждать его нельзя, поэтому помним, насколько он старый. */
export class Census {
  private last: Pick<Tally, "flowing" | "fastest" | "thickest"> = { flowing: 0, fastest: 0, thickest: 0 }; private taken = 0; private frame = 0; private busy = false; private gone = false;
  private readonly out: GPUBuffer;

  constructor(gpu: GPUDevice, private readonly memory: { counted: GPUBuffer }) { this.out = gpu.createBuffer({ size: TALLY_BYTES, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }); }

  get tally(): Tally { return { ...this.last, asked: this.taken, age: this.frame - this.taken }; }
  /** В мир добавили вещество: сколько из него текучих частиц как быстро оно влетело и как густо. Ответы, спрошенные раньше, уже не годятся. */
  joined(flowing: number, fastest: number, thickest: number): void { this.last = { flowing: this.last.flowing + flowing, fastest: Math.max(this.last.fastest, fastest), thickest: Math.max(this.last.thickest, thickest) }; this.taken = this.frame; }

  /** В конце кадра. count – записать программу переписи, then – что сделать сразу после неё. Запись отправляют сразу после, в той же задаче браузера: читать просим уже потом. */
  take(encoder: GPUCommandEncoder, count: (pass: GPUComputePassEncoder) => void, then?: () => void): void {
    this.frame++; if (this.busy || this.gone) return;
    const { counted } = this.memory, asked = this.frame; this.busy = true; encoder.clearBuffer(counted);
    const pass = encoder.beginComputePass(); count(pass); pass.end(); then?.(); encoder.copyBufferToBuffer(counted, 0, this.out, 0, TALLY_BYTES);
    void Promise.resolve().then(async () => {
      await this.out.mapAsync(GPUMapMode.READ); const [flowing, fastest, thickest] = new Uint32Array(this.out.getMappedRange()) as unknown as [number, number, number]; this.out.unmap();
      if (asked > this.taken) { this.last = { flowing, fastest: fastest / 1000, thickest: thickest * 1e-9 }; this.taken = asked; }
    }).catch(() => { /* сцену закрыли раньше, чем пришёл ответ */ }).finally(() => { this.busy = false; });
  }

  free(): void { this.gone = true; this.out.destroy(); }
}
