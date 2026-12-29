import { cook } from "../world/recipe";
import { wave } from "../world/trials";
import { SIZES } from "./catalog";
import type { Detail } from "./detail";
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

/** Сколько частиц тянет это устройство и на что уходит время. Чёткость всегда одна, иначе замеры не сравнить; второй раз рисуем грубо: разница – цена точек экрана. */
export async function measure(stage: Stage, menu: Menu, detail: Detail): Promise<void> {
  const { gpu } = stage, table = [["Частиц", "Физика", "Вода и свет", "Экран", "Всего, мс", "Кадров"]], frame = (e: GPUCommandEncoder) => { stage.way.frame(e); stage.draw(e); };
  let best = 0, next = "", points = 0; stage.busy = true; $("panel").hidden = true;
  try {
    for (const n of SIZES) {
      say(`Замер: ${number(n)} частиц…`);
      points = detail.hold("finest"); stage.build(cook(wave(n)), menu.light, true);
      const physics = await time(gpu, 60, e => stage.way.frame(e)), whole = await time(gpu, 60, frame);
      const few = detail.hold("coarsest"), rough = await time(gpu, 60, frame), rate = 1000 / whole;
      const screen = points > few ? Math.max(0, (whole - rough) / (1 - few / points)) : 0;
      table.push([number(n), number(physics, 1), number(Math.max(0, whole - physics - screen), 1), number(screen, 1), number(whole, 1), rate > 60 ? "60" : number(rate)]);
      if (rate >= 58) best = n; else next ||= ` ${number(n)} – уже ${number(rate)} кадров в секунду.`;
      if (physics > 40) break;
    }
    panel("Замер", [
      best ? `Плавно тянет ${number(best)} частиц.${next}` : "Плавно (60 кадров) не тянет даже самое малое число.",
      `Точек на экране: ${number(points / 1e6, 2)} млн.`,
      "Пришлите снимок этого экрана.",
    ], table);
  } finally { detail.hold(null); stage.busy = false; }
  menu.open(menu.which, true);
}
