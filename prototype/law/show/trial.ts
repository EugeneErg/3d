// Испытания: наша кривая рядом с измеренным.
import binary from "../../../build/trial.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import { steel } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";
import { number, plot, type Point, type Range } from "./chart.ts";
import { walk } from "./stage.ts";
import { names, stuffs, tests } from "./trials.ts";

interface Core {
  memory: WebAssembly.Memory; __wasm_call_ctors(): void; open(kind: number, how: number, grain: number, x: number, z: number, dice: number, fast: number): void; press(dt: number, pace: number, limit: number): number;
  parted(): number; torn(): number; changed(): number; stress(): number; neck(): number; top(): number; corners(): number; drawCorners(): number;
}
const scene = { kind: "stiff", title: "", hint: "", vessel: [4, 3, 4], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const middle = 2;  // м, где стоит столбик
const share = 9, handful = 60;  // мс кадра на счёт; прямых шагов между взглядами на часы
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const range = ([a, b]: Range, digits: number): string => (a === b ? number(a, digits) : `${number(a, digits)}–${number(b, digits)}`);
const fine = (mpa: number): number => (mpa < 1 ? 2 : mpa < 100 ? 1 : 0);
/** Высота кривой в точке e. */
const along = (line: readonly Point[], e: number): number | undefined => { const k = line.findIndex((p) => p[0] >= e); if (k < 0) return undefined; if (!k) return line[0]![1]; const [a, b] = [line[k - 1]!, line[k]!]; return a[1] + ((b[1] - a[1]) * (e - a[0])) / (b[0] - a[0] || 1); };

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera(), chart = find<HTMLCanvasElement>("chart"), choice = find<HTMLSelectElement>("stuff"), which = find<HTMLSelectElement>("test");
  tests.forEach((t, k) => which.add(new Option(t.title, String(k)))); names.forEach((n, k) => choice.add(new Option(n, String(k))));
  camera.yaw = 0.5; camera.pitch = 0.12;
  walk(canvas, camera);
  let dice = 77123, last = 0, worst = 0, usual = 0, kind = 0, test = tests[0]!, trial = test.trials[0]!, line: Point[] = [[0, 0]], peak = 0, until = 0, neck = 0, torn = false, fallen = false, dropped = false, over = false, going = true, tall = 0;
  const open = (): void => {
    kind = Number(choice.value); test = tests[Number(which.value)]!; trial = test.trials[kind]!; core.open(kind, Number(which.value), trial.grain, middle, middle, dice, trial.fast ?? 1);
    line = [[0, 0]]; peak = until = neck = worst = usual = tall = 0; torn = fallen = dropped = over = false; going = true; find("hold").textContent = "Пауза";
    find("note").textContent = trial.fast ? `${trial.note} Показ ускорен в ${trial.fast} раз.` : trial.note; find("realName").textContent = trial.real ?? "в жизни";
    find("untilName").textContent = test.until; find("peakName").textContent = trial.at ? `Напряжение при ${trial.at} %, МПа` : "Наибольшее напряжение, МПа";
    find("untilRow").hidden = !trial.known.until; find("neckRow").hidden = !trial.neck;
  };
  open();
  which.onchange = choice.onchange = open;
  find("fresh").onclick = () => { dice += 7919; open(); };
  find("hold").onclick = () => { going = !going; find("hold").textContent = going ? "Пауза" : "Дальше"; };
  /** Кадр опыта. */
  const live = (dt: number): void => {
    const t = performance.now();
    let busy = 1;
    if (!over || core.parted()) while ((busy = core.press(dt, trial.pace, handful)) && performance.now() - t < share);
    if (over) return;
    const ms = performance.now() - t, e = core.changed() * 100, s = core.stress() / 1e6, broken = !!core.parted();
    worst = Math.max(worst, ms); usual = usual * 0.95 + ms * 0.05; torn = !!core.torn();
    if (!busy && !broken && !fallen) { line.push([e, s]); peak = Math.max(peak, s); neck = core.neck() * 100; }  // пока рвётся, всё звенит: сила скачет
    if (!(fallen ||= torn && s < peak / 10)) until = e;  // как у ASTM E8: до падения силы ниже десятой доли наибольшей
    over = broken || (!!trial.first && torn) || (!!trial.end && e >= trial.end);
    if (fallen && !dropped) { dropped = true; line.push([until, 0]); }  // опыт кончился; дальше тянется последний лоскут, сила в нём звенит
    else if (broken && !dropped) line.push([e, 0]);
  };
  const frame = (now: number): void => {
    const dt = Math.min(1 / 30, last ? (now - last) / 1000 : 1 / 60);
    last = now;
    if (going && dt > 0) live(dt);
    const high = core.top();
    if (Math.abs(high - tall) > 0.002 && !core.parted()) { const far = (h: number): number => h * (canvas.clientWidth < canvas.clientHeight ? 1.75 : 1.5) + 0.12; if (!tall) camera.distance = far(high); else camera.distance *= far(high) / far(tall); tall = high; }
    camera.approach([middle, tall / 2, middle], camera.distance);
    const count = core.drawCorners();
    renderer.draw(scene, { corners: new Float32Array(core.memory.buffer, core.corners(), count * 11), balls: new Float32Array(), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes, [stuffs[kind]!, steel], camera);
    plot(chart, trial.known, test.change, line);
    const d = trial.digits, { known } = trial, more = over || fallen ? "" : "…";
    const real = trial.at && known.curve ? along(known.curve, trial.at)! : undefined, ours = trial.at ? along(line, trial.at) : peak;
    find("peakReal").textContent = real !== undefined ? number(real, fine(real)) : range(known.peak!, known.peak![0] % 1 ? 1 : 0); find("peakOurs").textContent = ours === undefined ? "…" : number(ours, fine(ours));
    if (known.until) { find("untilReal").textContent = range(known.until, d); find("untilOurs").textContent = number(until, d) + more; }
    if (trial.neck) { find("neckReal").textContent = range(trial.neck, 0); find("neckOurs").textContent = number(neck, 0) + more; }
    find("time").textContent = `${over ? (core.parted() ? "Разрушился." : torn && trial.first ? "Надорвался." : "Готово, цел.") : torn ? "Трещит." : "Нагружаем."} Счёт на кадр ${number(usual, 1)} мс, худший ${worst.toFixed(0)} мс`;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
