import { cook } from "../world/recipe";
import { wave } from "../world/trials";
import { SIZES } from "./catalog";
import type { Menu } from "./menu";
import type { Stage } from "./stage";
import { $, number, panel, say } from "./ui";

// Замер в обычном ритме: видеокарте всегда есть что делать. Если ждать после каждого кадра, телефон сбавляет её скорость.
const IN_FLIGHT = 3;
async function time(gpu: GPUDevice, n: number, each: (e: GPUCommandEncoder) => void): Promise<number> {
  const queue: Promise<undefined>[] = [];
  const go = () => { const e = gpu.createCommandEncoder(); each(e); gpu.queue.submit([e.finish()]); queue.push(gpu.queue.onSubmittedWorkDone()); };
  const turn = async (count: number) => { for (let i = 0; i < count; i++) { go(); if (queue.length > IN_FLIGHT) await queue.shift(); } };
  await turn(Math.ceil(n / 2));
  const t = performance.now();
  await turn(n);
  const spent = performance.now() - t;
  await Promise.all(queue);
  return spent / n;
}

/** Сколько частиц тянет это устройство. */
export async function measure(stage: Stage, menu: Menu): Promise<void> {
  const { gpu, canvas } = stage, table = [["Частиц", "Счёт, мс", "С картинкой, мс", "Кадров/с"]];
  let best = 0, next = ""; stage.busy = true; $("panel").hidden = true;
  try {
    for (const n of SIZES) {
      say(`Замер: ${number(n)} частиц…`);
      stage.build(cook(wave(n)), menu.light, true);
      const count = await time(gpu, 60, e => stage.way.frame(e));
      const whole = await time(gpu, 60, e => { stage.way.frame(e); stage.draw(e); });
      const rate = 1000 / whole;
      table.push([number(n), number(count, 1), number(whole, 1), rate > 60 ? "60" : number(rate)]);
      if (rate >= 58) best = n; else next ||= ` ${number(n)} – уже ${number(rate)} кадров в секунду.`;
      if (count > 120) break;
    }
    panel("Замер", [
      best ? `Плавно тянет ${number(best)} частиц.${next}` : "Плавно (60 кадров) не тянет даже самое малое число.",
      `Окно ${canvas.width}×${canvas.height}.`,
      "Пришлите снимок этого экрана.",
    ], table);
  } finally { stage.busy = false; }
  menu.open(menu.which, true);
}
