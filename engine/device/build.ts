/** Собирает программу видеокарты и, если не вышло, говорит, какую именно: в самой ошибке имени нет. Кому это важно, слушает у видеокарты событие BROKEN. */
export const BROKEN = "broken";
export function build<T>(gpu: GPUDevice, name: string, make: () => T): T {
  gpu.pushErrorScope("validation"); const made = make();
  gpu.popErrorScope().then(e => { if (e) gpu.dispatchEvent(new CustomEvent(BROKEN, { detail: { name, message: e.message } })); }, () => { /* видеокарта отключилась: об этом скажет lost */ });
  return made;
}
