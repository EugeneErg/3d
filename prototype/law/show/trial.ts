// Испытания: наша кривая рядом с измеренным, одно вещество или все сразу.
import binary from "../../../build/trial.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import { steel } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { ballSize } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";
import { number, plot, type Point, type Range } from "./chart.ts";
import { type Machine, Sample } from "./sample.ts";
import { walk } from "./stage.ts";
import { names, stuffs, tests } from "./trials.ts";
import { Tally } from "../../../pages/tally.ts";

interface Core extends Machine {
  memory: WebAssembly.Memory; objects(): number; particles(): number; __wasm_call_ctors(): void; open(x: number, z: number): void; add(kind: number, test: number, grain: number, pace: number, fast: number, x: number, z: number, dice: number): void;
  fall(dt: number): void; top(k: number): number; corners(): number; drawCorners(): number; balls(): number; drawBalls(): number;
}
const scene = { kind: "stiff", title: "", hint: "", vessel: [4, 3, 4], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const middle = 2, every = names.length;  // м, где середина ряда; номер выбора «все сразу»
const share = 9;  // мс кадра на счёт
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const range = ([a, b]: Range, digits: number): string => (a === b ? number(a, digits) : `${number(a, digits)}–${number(b, digits)}`);
const fine = (size: number): number => (size < 1 ? 2 : size < 100 ? 1 : 0);
/** Высота кривой в точке e. */
const along = (line: readonly Point[], e: number): number | undefined => { const k = line.findIndex((p) => p[0] >= e); if (k < 0) return undefined; if (!k) return line[0]![1]; const [a, b] = [line[k - 1]!, line[k]!]; return a[1] + ((b[1] - a[1]) * (e - a[0])) / (b[0] - a[0] || 1); };

type Row = readonly [name: string, real: string, ours: string];
const wait = (s: Sample): string => (s.settled ? "" : "…");
/** Главное число образца: измеренное и наше. */
function chief(s: Sample, name: string): Row {
  const { trial } = s, { known, at } = trial, real = at && known.curve ? along(known.curve, at) : undefined, ours = at ? along(s.line, at) : s.peak;
  return [name, real !== undefined ? number(real, fine(real)) : known.peak ? range(known.peak, known.peak[0] % 1 ? 1 : 0) : "–", ours === undefined ? "…" : number(ours, fine(ours)) + (at ? "" : wait(s))];
}
function rows(s: Sample): Row[] {
  const { trial, test } = s, { known } = trial, all = [chief(s, trial.at ? `Напряжение при ${trial.at} %, МПа` : test.peak)];
  if (test.until && known.until) all.push([test.until, range(known.until, trial.digits), number(s.until, trial.digits) + wait(s)]);
  if (test.extra && (trial.extra || !test.loads)) all.push([test.extra[0], trial.extra ? range(trial.extra, 0) : "–", number(s.extra * test.extra[1], 0) + wait(s)]);
  return all;
}

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera(), chart = find<HTMLCanvasElement>("chart"), choice = find<HTMLSelectElement>("stuff"), which = find<HTMLSelectElement>("test");
  tests.forEach((t, k) => which.add(new Option(t.title, String(k)))); [...names, "Все сразу"].forEach((n, k) => choice.add(new Option(n, String(k))));
  walk(canvas, camera);
  let dice = 77123, last = 0, worst = 0, usual = 0, going = true, tall = 0, samples: Sample[] = [], kinds: number[] = [];
  const open = (): void => {
    const way = Number(which.value), test = tests[way]!;
    names.forEach((_, k) => { choice.options[k]!.disabled = !test.trials[k]; });
    if (choice.selectedOptions[0]?.disabled) choice.value = String(test.trials.findIndex((t) => t));
    kinds = Number(choice.value) === every ? names.map((_, k) => k).filter((k) => test.trials[k]) : [Number(choice.value)];
    core.open(middle, middle);
    samples = kinds.map((kind, k) => { const t = test.trials[kind]!; const off = (k - (kinds.length - 1) / 2) * test.apart; core.add(kind, way, t.grain, t.pace, t.fast ?? 1, middle + (test.lies ? 0 : off), middle + (test.lies ? off : 0), dice);
      return new Sample(core, k, test, t); });
    worst = usual = tall = 0; going = true; find("hold").textContent = "Пауза";
    camera.yaw = test.wide ? 0.35 : !test.lies ? (samples.length > 1 ? 0.25 : 0.5) : samples.length > 1 ? -1.25 : -1.15; camera.pitch = test.together && samples.length > 1 ? 0.42 : samples.length > 1 ? 0.2 : 0.12;
    const one = samples.length === 1 ? samples[0]!.trial : undefined, haste = one?.fast && one.fast > 1 ? ` Показ ускорен в ${one.fast} раз.` : one?.fast && !test.loads ? ` Показ замедлен в ${Math.round(1 / one.fast)} раз.` : "";
    find("note").textContent = one ? one.note + haste : test.note ?? "Числа у каждого вещества свои; подробности и кривая – если выбрать одно.";
    find("realName").textContent = (one ? one.real : test.real) ?? "в жизни"; chart.hidden = !one;
  };
  open();
  which.onchange = () => { if (tests[Number(which.value)]!.together) choice.value = String(every); open(); };
  choice.onchange = open;
  find("fresh").onclick = () => { dice += 7919; open(); };
  find("hold").onclick = () => { going = !going; find("hold").textContent = going ? "Пауза" : "Дальше"; };
  const table = (all: readonly Row[]): void => { find("rows").replaceChildren(...all.map((row) => { const tr = document.createElement("tr"); row.forEach((text, k) => { const td = document.createElement("td"); td.className = ["", "real", "ours"][k]!; td.textContent = text; tr.append(td); }); return tr; })); };
  /** Отойти настолько, чтобы образцы поместились. */
  const frameAll = (): void => {
    const high = Math.max(...samples.map((s) => core.top(s.k))), wide = canvas.clientWidth / canvas.clientHeight;
    if (Math.abs(high - tall) > 0.002 && !samples.some((s) => s.parted)) {
      const span = Math.max(samples.length > 1 ? samples.length * samples[0]!.test.apart : 0, samples[0]!.test.wide ?? 0), far = (h: number): number => Math.max(h * (wide < 1 ? 1.75 : 1.5) + (samples[0]!.test.loads ? 0.12 : 0.26), (span * 1.05) / Math.min(wide, 2) + 0.05);
      camera.distance = tall ? (camera.distance * far(high)) / far(tall) : far(high); tall = high;
    }
    camera.approach([middle, tall / 2, middle], camera.distance);
  };
  const tally = new Tally(() => ({ objects: core.objects(), particles: core.particles() }));
  const frame = (now: number): void => {
    const dt = Math.min(1 / 30, last ? (now - last) / 1000 : 1 / 60);
    last = now;
    if (going && dt > 0) {
      const from = performance.now(), running = samples.filter((s) => !s.over).length;
      for (const s of samples) s.live(dt, share / Math.max(1, running));
      core.fall(dt);
      if (running) { const ms = performance.now() - from; worst = Math.max(worst, ms); usual = usual * 0.95 + ms * 0.05; }
    }
    frameAll();
    const corners = core.drawCorners(), balls = core.drawBalls(), view = (at: number, length: number): Float32Array => new Float32Array(core.memory.buffer, at, length);
    renderer.draw(scene, { corners: view(core.corners(), corners * 11), balls: view(core.balls(), balls * ballSize), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes, [...stuffs, steel], camera);
    const one = samples.length === 1 ? samples[0]! : undefined;
    if (one) plot(chart, one.trial.known, one.test.axes, one.line);
    table(one ? rows(one) : samples.map((s, k) => chief(s, `${names[kinds[k]!]}: ${s.trial.at ? `МПа при ${s.trial.at} %` : s.test.axes.up}`)));
    const done = samples.filter((s) => s.settled).length, state = !one ? (done < samples.length ? `Готово ${done} из ${samples.length}.` : "Все готовы.") : one.broken ? "Разрушился." : one.over ? (one.torn ? "Надорван, но не разошёлся." : "Готово, цел.") : one.torn ? "Трещит." : one.test.loads ? "Нагружаем." : "Летит.";
    find("time").textContent = `${state} Счёт на кадр ${number(usual, 1)} мс, худший ${worst.toFixed(0)} мс`;
    tally.frame(now);
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
