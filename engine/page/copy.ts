import type { Vec3 } from "../math/vector";
import type { Deed } from "./diary";
import type { Menu, Choice } from "./menu";
import type { Stage } from "./stage";
import type { Trouble } from "./trouble";
import { $, number, panel } from "./ui";

/** Сцена текстом: что открыто, чем вмешались и когда, откуда смотрят, на чём идёт. bodies – сами твёрдые тела, сжатые: их возвращаем как есть. Воду повторяем по действиям. */
interface Copy { w3d: 1; version: string; choice: Choice; time: number; whole: boolean; notes: [number, ...Deed][]; camera: { look: Vec3; distance: number; turn: number; tilt: number }; health: string; beat: number; screen: number[]; on: string; trouble: string[]; bodies?: string }

const squeeze = async (bytes: Uint8Array<ArrayBuffer>, by: CompressionStream | DecompressionStream) => new Uint8Array(await new Response(new Blob([bytes]).stream().pipeThrough(by as ReadableWritablePair<Uint8Array<ArrayBuffer>, Uint8Array<ArrayBuffer>>)).arrayBuffer());
const text = (bytes: Uint8Array) => { let s = ""; for (let i = 0; i < bytes.length; i += 4096) s += String.fromCharCode(...bytes.subarray(i, i + 4096)); return btoa(s); };
const bytes = (text: string) => Uint8Array.from(atob(text), c => c.charCodeAt(0));

export async function copyOf(stage: Stage, menu: Menu, trouble: Trouble, beat: number): Promise<string> {
  const { camera, diary, way, canvas } = stage, notes = [...diary.notes], { time, full } = diary, [state, { firm, gone, bad, lost }] = await Promise.all([way.save(), way.health()]), { look, distance, turn, tilt } = camera;
  const copy: Copy = {
    w3d: 1, version: $("version").textContent!, choice: menu.choice, time, whole: full, notes, camera: { look, distance, turn, tilt }, health: `${firm} / ${gone} / ${bad} / ${lost}`, beat, screen: [canvas.width, canvas.height, innerWidth, innerHeight], on: navigator.userAgent, trouble: trouble.heard,
    ...(state && { bodies: text(await squeeze(state, new CompressionStream("deflate-raw"))) }),
  };
  // Шести знаков хватает: точнее видеокарта и сама не помнит.
  return JSON.stringify(copy, (_, v: unknown) => typeof v === "number" ? Number(v.toPrecision(6)) : v);
}

/** Ставит сцену из текста. replay – прожить её заново по действиям, даже если тела записаны. */
export async function paste(stage: Stage, menu: Menu, from: string, run: (parts: number) => Promise<void>, replay = false): Promise<Copy> {
  const copy = JSON.parse(from.slice(from.indexOf("{\"w3d\""))) as Copy; menu.choice = copy.choice; stage.busy = true;
  if (copy.bodies && !replay) { stage.way.load(await squeeze(bytes(copy.bodies), new DecompressionStream("deflate-raw"))); stage.diary.time = copy.time; }
  else {
    for (const [at, ...deed] of copy.notes) { await run(at - stage.diary.time); act(stage, menu, deed); }
    await run(copy.time - stage.diary.time);
  }
  Object.assign(stage.camera, copy.camera); return copy;
}
function act(stage: Stage, menu: Menu, deed: Deed): void {
  switch (deed[0]) {
    case "use": stage.tool = stage.scene.tools[deed[1]]!; stage.use(deed[2], deed[3]); break;
    case "lead": stage.lead(deed[1]); break;
    case "push": stage.push(deed[1]); break;
    case "guide": stage.guide(deed[1]); break;
    case "air": stage.air(deed[1]); break;
    case "pull": menu.pulls(deed[1]); break;
  }
}

/** Кладёт в буфер. Safari разрешает это только сразу после касания, а запись готовится дольше, поэтому второй раз нажимают на готовое. */
export async function offer(stage: Stage, menu: Menu, trouble: Trouble, beat: number): Promise<void> {
  const ready = await copyOf(stage, menu, trouble, beat);
  panel("Копия сцены", [`${stage.scene.name}, ${number(stage.diary.time / 60, 1)} с, ${number(ready.length / 1024)} КБ. Нажмите «Скопировать» и вставьте в чат вместе со словами, что не так.`]);
  const box = document.createElement("textarea"), press = document.createElement("button"); box.readOnly = true; box.value = ready; box.rows = 4; box.setAttribute("aria-label", "Копия сцены"); press.textContent = "Скопировать";
  press.onclick = async () => {
    box.focus(); box.select(); box.setSelectionRange(0, ready.length); let done = document.execCommand("copy");
    if (!done) try { await navigator.clipboard.writeText(ready); done = true; } catch { /* скажем ниже */ }
    press.textContent = done ? "Скопировано" : "Не вышло: выделите текст и скопируйте сами";
  };
  $("panel").insertBefore(box, $("panel").lastElementChild); $("panel").insertBefore(press, $("panel").lastElementChild);
}
