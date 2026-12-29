// Замер: сколько длится удар на этой видеокарте.
import { brick, type V } from "./mesh"; import { Strike } from "./strike"; import { MATTERS, seeded } from "./matters";
const SIZE: V = [0.18, 0.648, 0.216];
/** time – сколько удара посчитать, с; most – не дольше стольких шагов. */
export async function strike(gpu: GPUDevice, name: string, step: number, time: number, most = Infinity) {
  const dice = seeded(5), mesh = brick(SIZE, step, dice), s = new Strike(gpu, mesh, MATTERS[name]!, [0, 0.55 * SIZE[1], -SIZE[2] / 2 - 0.1], 11, dice), need = Math.ceil(time / s.dt), steps = Math.min(need, most); s.run(4); await s.done();
  const t = performance.now(); for (let k = 0; k < steps; k += 50) { s.run(Math.min(50, steps - k)); if (k % 200 === 150) await s.done(); } await s.done(); const ms = performance.now() - t, end = await s.outcome(); s.free();
  return { name, parts: mesh.cells.length, steps, need, each: ms / steps, whole: ms / steps * need, ...end };
}
export async function device(): Promise<GPUDevice> { const a = await navigator.gpu?.requestAdapter({ powerPreference: "high-performance" }); if (!a) throw new Error("Здесь нет WebGPU"); return a.requestDevice(); }
Object.assign(globalThis, { bench: { strike, device } });

const $ = (id: string) => document.getElementById(id)!, lines: string[] = [];
$("go").addEventListener("click", async () => {
  const go = $("go") as HTMLButtonElement, list = $("list"); go.disabled = true; list.hidden = false; list.replaceChildren(); lines.length = 0;
  try {
    const gpu = await device(); let lost = false; void gpu.lost.then(() => { lost = true; });
    for (const [step, title] of [[0.036, "Крупные части"], [0.027, "Средние"], [0.018, "Мелкие"]] as const) {
      $("say").textContent = `Считаю: ${title.toLowerCase()}…`; const r = await strike(gpu, "гранит", step, 0.004, 1500); if (lost) throw new Error("Видеокарта отключилась");
      const row = document.createElement("div"), a = document.createElement("dt"), b = document.createElement("dd"), all = `${(r.whole / 1000).toFixed(2).replace(".", ",")} с`; a.textContent = `${title}, ${r.parts.toLocaleString("ru")}`; b.textContent = all; row.append(a, b); list.append(row);
      lines.push(`${title}, ${r.parts}: весь удар ${all}, шаг ${(r.each * 1000).toFixed(0)} мкс${r.bad ? `, брак ${r.bad}` : ""}`);
    }
    $("say").textContent = "Готово. Пришлите эти три числа."; $("copy").hidden = false;
  } catch (e) { $("say").textContent = `Не получилось: ${e instanceof Error ? e.message : e}`; }
  go.disabled = false; go.textContent = "Ещё раз";
});
$("copy").addEventListener("click", async () => { try { await navigator.clipboard.writeText(lines.join("\n")); $("copy").textContent = "Скопировано"; } catch { $("say").textContent = lines.join("; "); } });
