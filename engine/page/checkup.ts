import { RECIPES } from "../world/recipes";
import type { Menu } from "./menu";
import type { Stage } from "./stage";
import type { Trouble } from "./trouble";
import { $, number, panel, say } from "./ui";

const FRAMES = 90;
/** Сколько твёрдых на месте, сколько улетело и сколько испортилось (место – не число). */
async function state(stage: Stage): Promise<string> { const { firm, gone, bad } = await stage.way.health(); return `${firm} / ${gone} / ${bad}`; }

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
