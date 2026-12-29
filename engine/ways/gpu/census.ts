/** Что насчитала видеокарта: сколько частиц течёт, как быстра самая быстрая, м/с, на каком кадре спросили и сколько кадров с тех пор прошло. */
export interface Tally { flowing: number; fastest: number; asked: number; age: number }

/** Перепись населения мира. Видеокарта считает, ответ приходит через кадр-другой: ждать его нельзя, поэтому помним, насколько он старый. */
export class Census {
  private last: Pick<Tally, "flowing" | "fastest"> = { flowing: 0, fastest: 0 }; private taken = 0; private frame = 0; private busy = false; private gone = false;
  private readonly out: GPUBuffer;

  constructor(gpu: GPUDevice, private readonly memory: { counted: GPUBuffer }) { this.out = gpu.createBuffer({ size: 8, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }); }

  get tally(): Tally { return { ...this.last, asked: this.taken, age: this.frame - this.taken }; }
  /** В мир добавили вещество: сколько из него текучих частиц и как быстро оно влетело. Ответы, спрошенные раньше, уже не годятся. */
  joined(flowing: number, fastest: number): void { this.last = { flowing: this.last.flowing + flowing, fastest: Math.max(this.last.fastest, fastest) }; this.taken = this.frame; }

  /** В конце кадра. count – записать программу переписи, then – что сделать сразу после неё. Запись отправляют сразу после, в той же задаче браузера: читать просим уже потом. */
  take(encoder: GPUCommandEncoder, count: (pass: GPUComputePassEncoder) => void, then?: () => void): void {
    this.frame++; if (this.busy || this.gone) return;
    const { counted } = this.memory, asked = this.frame; this.busy = true; encoder.clearBuffer(counted);
    const pass = encoder.beginComputePass(); count(pass); pass.end(); then?.(); encoder.copyBufferToBuffer(counted, 0, this.out, 0, 8);
    void Promise.resolve().then(async () => {
      await this.out.mapAsync(GPUMapMode.READ); const [flowing, fastest] = new Uint32Array(this.out.getMappedRange()) as unknown as [number, number]; this.out.unmap();
      if (asked > this.taken) { this.last = { flowing, fastest: fastest / 1000 }; this.taken = asked; }
    }).catch(() => { /* сцену закрыли раньше, чем пришёл ответ */ }).finally(() => { this.busy = false; });
  }

  free(): void { this.gone = true; this.out.destroy(); }
}
