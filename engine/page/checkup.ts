import { FORM, MIX } from "../world/records";
import { RECORD } from "../ways/gpu/bodies/store";
import { RECIPES } from "../world/recipes";
import type { Menu } from "./menu";
import type { Stage } from "./stage";
import type { Trouble } from "./trouble";
import { $, number, panel, say } from "./ui";

const FRAMES = 90;
/** Читает числа из памяти видеокарты. */
async function read(gpu: GPUDevice, from: GPUBuffer): Promise<Float32Array> {
  const out = gpu.createBuffer({ size: from.size, usage: GPUBufferUsage.COPY_DST | GPUBufferUsage.MAP_READ }), e = gpu.createCommandEncoder();
  e.copyBufferToBuffer(from, 0, out, 0, from.size); gpu.queue.submit([e.finish()]); await out.mapAsync(GPUMapMode.READ); const a = new Float32Array(out.getMappedRange().slice(0)); out.destroy(); return a;
}
/** Сколько твёрдых частиц на месте, сколько улетело и сколько испортилось (место – не число). */
async function state(stage: Stage): Promise<string> {
  const { solver, bodies, gpu } = stage;
  if (bodies) { const b = await read(gpu, bodies.body); let gone = 0, bad = 0; for (let k = 0; k < bodies.count; k++) { const y = b[k * RECORD + 1]!; if (Number.isNaN(y)) bad++; else if (y < -9) gone++; } return `${bodies.loose} / ${gone} / ${bad}`; }
  if (!solver) return "–"; const place = await read(gpu, solver.memory.place), mixes = await read(gpu, solver.memory.mixes); let firm = 0, gone = 0, bad = 0;
  for (let p = 0; p < solver.count; p++) { const y = place[p * 4 + 1]!; if (Number.isNaN(y)) bad++; else if (y < -9) gone++; else if (mixes[p * MIX + FORM]! > 0) firm++; }
  return `${firm} / ${gone} / ${bad}`;
}

/** Самопроверка на этом устройстве: каждая сцена идёт полторы секунды мира. Видно, где видеокарта ошиблась первой. */
export async function checkup(stage: Stage, menu: Menu, trouble: Trouble): Promise<void> {
  const { gpu } = stage, table = [["Сцена", "Было", "Стало", "Мс", "Дольше всего"]], was = menu.which, notes: string[] = [];
  for (const name of ["forge", ...Object.keys(RECIPES)]) {
    if (trouble.lost) break;
    menu.open(name, true); stage.busy = true; say(`Проверка: ${stage.scene.name}…`);
    let before = "–", after = "–", all = 0, most = 0, frame = 0; const heard = trouble.heard.length;
    try {
      before = await state(stage);
      for (; frame < FRAMES && !trouble.lost && trouble.heard.length === heard; frame++) {
        const t = performance.now(), e = gpu.createCommandEncoder(); stage.advance(); stage.draw(e); gpu.queue.submit([e.finish()]); await gpu.queue.onSubmittedWorkDone();
        const spent = performance.now() - t; all += spent; most = Math.max(most, spent);
      }
      after = await state(stage);
    } catch (e) { notes.push(`${stage.scene.name}: ${e instanceof Error ? e.message : String(e)}`); }
    if (trouble.lost || trouble.heard.length > heard) notes.push(`${stage.scene.name}, кадр ${frame}: ${trouble.heard.slice(heard).join(" | ") || trouble.lost}`);
    table.push([stage.scene.name, before, after, number(all / Math.max(frame, 1), 1), number(most)]);
  }
  stage.busy = false;
  panel("Проверка", ["Было и стало – частиц или тел: твёрдых / улетело / испорчено.", ...(notes.length ? notes : ["Ошибок нет."]), "Пришлите снимок этого экрана."], table);
  if (!trouble.lost) menu.open(was, true); $("panel").hidden = false;
}
