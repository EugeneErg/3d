// Растяжение: наша кривая рядом с измеренным. Рецепт опыта – вещество, скорость и числа из справочника; физики здесь нет.
import binary from "../../../build/pull.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, iron, lead, rubber, steel } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";
import { walk } from "./stage.ts";

interface Core {
  memory: WebAssembly.Memory; __wasm_call_ctors(): void; open(kind: number, grain: number, dice: number): void; pull(dt: number, pace: number, limit: number): number;
  parted(): number; torn(): number; stretched(): number; stress(): number; neck(): number; top(): number; corners(): number; drawCorners(x: number, z: number): number;
}
type Range = readonly [number, number];
interface Trial { stuff: Stuff; pace: number; grain: number; digits: number; peak: Range; until: Range; neck?: Range; first?: boolean; note: string }  // first – кончить на первом надрыве: дальше счёт ещё не держит; pace – м/с; grain – блок, м; digits – знаков у процентов; МПа и проценты из опытов
const trials: Trial[] = [
  { stuff: iron, pace: 0.02, grain: 0.008, digits: 0, peak: [380, 475], until: [28, 40], neck: [57, 66], note: "Сталь 1020, горячий прокат. Утончается в шейку и рвётся." },
  { stuff: lead, pace: 0.02, grain: 0.008, digits: 0, peak: [12, 17], until: [31, 60], note: "Не сошлось: числа свинца взяты для быстрого удара, скорости закон ещё не знает." },
  { stuff: rubber, pace: 0.1, grain: 0.012, digits: 0, peak: [21, 28], until: [705, 771], first: true, note: "Рвётся позже измеренного. Разрыв до конца не досчитан: останавливаемся на первом надрыве." },
  { stuff: granite, pace: 2e-5, grain: 0.008, digits: 3, peak: [12.5, 12.5], until: [0.031, 0.031], note: "Растягивается на 0,05 мм, глазом не видно. Лопается сразу." },
];
const scene = { kind: "stiff", title: "", hint: "", vessel: [4, 3, 4], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const middle = 2;  // м, где стоит брусок
const share = 9, handful = 60;  // мс кадра на счёт; прямых шагов между взглядами на часы
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const number = (x: number, digits: number): string => x.toFixed(digits).replace(".", ",");
const range = ([a, b]: Range, digits = 0): string => (a === b ? number(a, digits) : `${number(a, digits)}–${number(b, digits)}`);
const step = (span: number): number => { const p = 10 ** Math.floor(Math.log10(span / 4)); return [1, 2, 5, 10].map((k) => k * p).find((s) => span / s <= 5)!; };

/** График: по горизонтали удлинение, по вертикали сила на исходную площадь. Полоса – где в опытах наибольшее напряжение и разрыв. */
function plot(canvas: HTMLCanvasElement, trial: Trial, line: readonly (readonly [number, number])[]): void {
  const ratio = devicePixelRatio, w = canvas.clientWidth, h = canvas.clientHeight, g = canvas.getContext("2d")!;
  if (canvas.width !== Math.round(w * ratio) || canvas.height !== Math.round(h * ratio)) { canvas.width = Math.round(w * ratio); canvas.height = Math.round(h * ratio); }
  g.setTransform(ratio, 0, 0, ratio, 0, 0); g.clearRect(0, 0, w, h);
  const far = Math.max(trial.until[1] * 1.15, ...line.map((p) => p[0] * 1.05)), high = Math.max(trial.peak[1] * 1.2, ...line.map((p) => p[1] * 1.08)), left = 46, right = 10, top = 22, foot = 24;
  const x = (e: number): number => left + (e / far) * (w - left - right), y = (s: number): number => h - foot - (s / high) * (h - top - foot);
  g.font = "12px system-ui, sans-serif"; g.lineWidth = 1; g.strokeStyle = "rgba(22,37,44,.14)"; g.fillStyle = "#4a5c64";
  g.textAlign = "right"; g.textBaseline = "middle";
  for (let s = 0, d = step(high); s <= high; s += d) { g.beginPath(); g.moveTo(left, y(s)); g.lineTo(w - right, y(s)); g.stroke(); g.fillText(number(s, d < 1 ? 1 : 0), left - 6, y(s)); }
  g.textAlign = "center"; g.textBaseline = "top";
  for (let e = 0, d = step(far); e <= far; e += d) g.fillText(number(e, d < 0.1 ? 2 : d < 1 ? 1 : 0), x(e), h - foot + 6);
  g.textAlign = "left"; g.fillText("МПа", 6, 3); g.textAlign = "right"; g.fillText("удлинение, %", w - right, 3);
  const thick = 5;  // точки толщины у чисел без разброса
  g.fillStyle = "rgba(196,98,16,.22)";
  const [y1, y0] = [y(trial.peak[1]), y(trial.peak[0])], [x0, x1] = [x(trial.until[0]), x(trial.until[1])];
  g.fillRect(left, Math.min(y1, y0 - thick), w - left - right, Math.max(thick, y0 - y1));
  g.fillRect(Math.min(x0, x1 - thick), top, Math.max(thick, x1 - x0), h - top - foot);
  g.strokeStyle = "#0a5f98"; g.lineWidth = 2.5; g.lineJoin = "round"; g.beginPath();
  line.forEach(([e, s], k) => (k ? g.lineTo(x(e), y(s)) : g.moveTo(x(e), y(s))));
  g.stroke();
}

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera(), chart = find<HTMLCanvasElement>("chart"), choice = find<HTMLSelectElement>("stuff");
  camera.yaw = 0.5; camera.pitch = 0.12;
  walk(canvas, camera);
  let dice = 77123, last = 0, worst = 0, usual = 0, kind = 0, trial = trials[0]!, line: [number, number][] = [[0, 0]], peak = 0, until = 0, neck = 0, torn = 0, over = false, going = true, tall = 0;
  const open = (): void => {
    kind = Number(choice.value); trial = trials[kind]!; core.open(kind, trial.grain, dice);
    line = [[0, 0]]; peak = until = neck = torn = worst = usual = 0; over = false; going = true; find("hold").textContent = "Пауза"; tall = 0;
    find("note").textContent = trial.note;
  };
  open();
  choice.onchange = open;
  find("fresh").onclick = () => { dice += 7919; open(); };
  find("hold").onclick = () => { going = !going; find("hold").textContent = going ? "Пауза" : "Дальше"; };
  const frame = (now: number): void => {
    const dt = Math.min(1 / 30, last ? (now - last) / 1000 : 1 / 60);
    last = now;
    if (going && dt > 0) {
      const t = performance.now();
      let busy = 1;
      if (!over || core.parted()) while ((busy = core.pull(dt, trial.pace, handful)) && performance.now() - t < share);
      const ms = performance.now() - t;
      if (!over) {
        worst = Math.max(worst, ms); usual = usual * 0.95 + ms * 0.05;
        const e = core.stretched() * 100, s = core.stress() / 1e6;
        if (core.torn()) torn += dt;
        if (!busy && !core.parted()) { line.push([e, s]); peak = Math.max(peak, s); neck = core.neck() * 100; }  // пока рвётся, брусок звенит: сила скачет
        if (s > peak / 20) until = e;
        over = !!core.parted() || (!!trial.first && torn > 0);
        if (over && core.parted()) line.push([e, 0]);
      }
    }
    const high = core.top();
    if (Math.abs(high - tall) > 0.002) { const close = canvas.clientWidth < canvas.clientHeight ? 1.75 : 1.5; if (!tall) camera.distance = high * close + 0.12; else camera.distance *= (high * close + 0.12) / (tall * close + 0.12); tall = high; }
    camera.approach([middle, tall / 2, middle], camera.distance);
    const count = core.drawCorners(middle, middle);
    renderer.draw(scene, { corners: new Float32Array(core.memory.buffer, core.corners(), count * 11), balls: new Float32Array(), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes, [trial.stuff, steel], camera);
    plot(chart, trial, line);
    const d = trial.digits, small = trial.peak[0] < 100 ? 1 : 0;
    find("peakReal").textContent = range(trial.peak, small && trial.peak[0] % 1 ? 1 : 0); find("peakOurs").textContent = number(peak, small);
    find("untilReal").textContent = range(trial.until, d); find("untilOurs").textContent = number(until, d) + (over ? "" : "…");
    find("neckRow").hidden = !trial.neck; if (trial.neck) { find("neckReal").textContent = range(trial.neck); find("neckOurs").textContent = number(neck, 0) + (over ? "" : "…"); }
    find("time").textContent = `${over ? (core.parted() ? "Порвался." : "Надорвался.") : torn ? "Рвётся." : "Тянем."} Счёт на кадр ${number(usual, 1)} мс, худший ${worst.toFixed(0)} мс`;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
