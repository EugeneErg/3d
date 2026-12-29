/** Собирает программу видеокарты и, если не вышло, говорит, какую именно: в самой ошибке имени нет. Кому это важно, слушает у видеокарты событие BROKEN. */
export const BROKEN = "broken";
export function build<T>(gpu: GPUDevice, name: string, make: () => T): T {
  gpu.pushErrorScope("validation"); const made = make();
  gpu.popErrorScope().then(e => { if (e) gpu.dispatchEvent(new CustomEvent(BROKEN, { detail: { name, message: e.message } })); }, () => { /* видеокарта отключилась: об этом скажет lost */ });
  return made;
}

/** Собирает программу счёта. Кто собирает набор программ, не знает, ждут его сейчас или готовят впрок. */
export type Maker = (name: string, what: GPUComputePipelineDescriptor) => GPUComputePipeline;
/** Сразу: первый запуск подождёт. */
export const atOnce = (gpu: GPUDevice): Maker => (name, what) => build(gpu, name, () => gpu.createComputePipeline(what));
/** Впрок, не останавливая картинку: сначала узнаём, что понадобится, собираем в стороне, потом раздаём готовое в том же порядке. */
export async function ahead<T>(gpu: GPUDevice, make: (maker: Maker) => T): Promise<T> {
  const asked: Promise<GPUComputePipeline>[] = []; make((_, what) => { asked.push(gpu.createComputePipelineAsync(what)); return {} as GPUComputePipeline; });
  const done = await Promise.all(asked); let next = 0; return make(() => done[next++]!);
}
