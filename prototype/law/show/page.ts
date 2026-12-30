// Четыре куба под одинаковыми шарами: живой расчёт, время растянуто в сотни раз.
import binary from "../../../build/law.wasm";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, iron, lead, rubber, steel } from "../../../web/src/domain/stiff.ts";
import type { Shapes } from "../../../web/src/infrastructure/stiffEngine.ts";
import { ballSize } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";

interface Core {
  memory: WebAssembly.Memory; __wasm_call_ctors(): void;
  open(speed: number, fine: number, rough: number, dice: number): void; think(k: number, steps: number): number; known(k: number): number; foresee(): number; show(time: number): void;
  pieces(k: number): number; largest(k: number): number; dented(k: number): number;
  corners(): number; drawCorners(only: number, sliced: number): number; balls(): number; drawBalls(only: number): number;
}
const names = ["Гранит", "Железо", "Свинец", "Резина"], stuffs: Stuff[] = [granite, iron, lead, rubber, steel];
const scene = { kind: "stiff", title: "", hint: "", vessel: [0.6, 0.3, 0.6], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
// Удар известен заранее, пока шар летит: считаем его понемногу в каждом кадре.
const flight = 1.1, budget = 8, tick = 1 / 60, front = 5, fine = 0.012, rough = 0.02;  // с полёта на экране; мс счёта на кадр; шаг мира, с; на сколько шагов мир впереди экрана; м под шаром и вдали
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const core = (await WebAssembly.instantiate(binary as unknown as BufferSource, {})).instance.exports as unknown as Core;
  core.__wasm_call_ctors();  // начальные значения: один раз, иначе они ставятся при каждом вызове
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera();
  const place = (k: number): [number, number] => [0.3 + (k & 1 ? 0.13 : -0.13), 0.3 + (k & 2 ? 0.13 : -0.13)];
  // Один куб – вблизи: в разрезе сбоку, целый чуть сверху. Глубину вмятины не увеличиваем.
  let one = -1, bare = false, cut = true;
  const look = (k: number): void => {
    one = k; find("cut").hidden = k < 0; find("cut").textContent = cut ? "Целый" : "Разрез";
    if (k < 0) { camera.yaw = 0.35; camera.pitch = 0.5; camera.frame(scene.vessel); camera.zoom(0.68); return; }
    const [x, z] = place(k);
    camera.yaw = cut ? 0 : 0.35; camera.pitch = cut ? 0.06 : 0.62; camera.approach([x, cut ? 0.075 : 0.06, z], cut ? 0.27 : 0.4);
  };
  look(-1);
  find<HTMLSelectElement>("look").onchange = (e) => look(Number((e.target as HTMLSelectElement).value));
  find("cut").onclick = () => { cut = !cut; look(one); };
  find("bare").onclick = () => { bare = !bare; find("bare").textContent = bare ? "С шарами" : "Без шаров"; };
  const labels = names.map((name) => { const p = document.createElement("p"); p.innerHTML = `<b>${name}</b><span></span>`; find("labels").append(p); return p; });
  const spent = names.map(() => 0);  // мс счёта на каждый куб
  let speed = 10, pace = 1, running = false, time = 0, last = 0, dice = 77123, worst = 0, spare = NaN, thought = false, clock = 0;
  // time – с от касания; до него шар летит. pace – во сколько раз время на экране медленнее настоящего.
  const open = (): void => { core.open(speed, fine, rough, dice); running = thought = false; time = -flight / pace; worst = 0; clock = 0; spare = NaN; spent.fill(0); core.show(-1); };
  open();
  find("strike").onclick = () => { if (time > -flight / pace) { dice += 7919; open(); } running = true; last = 0; };
  find<HTMLSelectElement>("pace").onchange = (e) => { pace = Number((e.target as HTMLSelectElement).value); open(); };
  find<HTMLSelectElement>("speed").onchange = (e) => { speed = Number((e.target as HTMLSelectElement).value); open(); };
  const fingers = new Map<number, PointerEvent>();
  canvas.onpointerdown = (e) => { fingers.set(e.pointerId, e); canvas.setPointerCapture(e.pointerId); };
  canvas.onpointermove = (e) => {
    const old = fingers.get(e.pointerId);
    if (!old) return;
    const second = [...fingers.values()].find((f) => f.pointerId !== e.pointerId);
    if (second) camera.zoom(Math.hypot(old.clientX - second.clientX, old.clientY - second.clientY) / Math.max(1, Math.hypot(e.clientX - second.clientX, e.clientY - second.clientY)));
    else camera.turn((e.clientX - old.clientX) * 0.006, (e.clientY - old.clientY) * 0.006);
    fingers.set(e.pointerId, e);
  };
  canvas.onpointercancel = canvas.onpointerup = (e) => { fingers.delete(e.pointerId); };
  canvas.onwheel = (e) => { e.preventDefault(); camera.zoom(Math.exp(e.deltaY * 0.001)); };

  const frame = (now: number): void => {
    const from = performance.now();
    if (running) {
      time += Math.min(0.05, last ? (now - last) / 1000 : 0) / pace;
      // Сначала тот удар, который понадобится раньше. Не успели к сроку – кадр длиннее, но на экране ничего не стоит на месте.
      const need = (): number => names.reduce((far, _, k) => Math.min(far, core.known(k)), 1e9), free = (): boolean => performance.now() - from < budget;
      while (!thought && (free() || need() < time + 2 * tick)) {
        const k = names.reduce((first, _, i) => core.known(i) < core.known(first) ? i : first, 0), t = performance.now();
        core.think(k, 16); spent[k]! += performance.now() - t;
        thought = need() > 1e8;
      }
      while (clock < time || (free() && clock < Math.max(time, 0) + front * tick && need() > clock + 2 * tick)) clock = core.foresee();
      if (Number.isNaN(spare) && clock >= front * tick) spare = -time * pace * 1000;
      if (time < 0.5) worst = Math.max(worst, performance.now() - from);
      core.show(time);
    }
    last = now;
    const view = (at: number, length: number) => new Float32Array(core.memory.buffer, at, length);
    const shapes = { corners: view(core.corners(), core.drawCorners(one, one >= 0 && cut ? 1 : 0) * 11), balls: view(core.balls(), bare ? 0 : core.drawBalls(one) * ballSize), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes;
    renderer.draw(scene, shapes, stuffs, camera);
    const w = canvas.clientWidth, h = canvas.clientHeight, [sx, sy] = camera.spread(w / h), eye = camera.position, dot = (a: readonly number[], b: readonly number[]) => a[0]! * b[0]! + a[1]! * b[1]! + a[2]! * b[2]!;
    labels.forEach((p, k) => {
      const [x, z] = place(k), d = [x - eye[0], -0.012 - eye[1], z + 0.07 - eye[2]], far = dot(d, camera.forward);
      p.style.transform = `translate(-50%,0) translate(${(w / 2) * (1 + dot(d, camera.right) / far / sx)}px,${(h / 2) * (1 - dot(d, camera.up) / far / sy)}px)`;
      p.hidden = one >= 0 && one !== k;
      const n = core.pieces(k), dent = core.dented(k) * 1000;
      p.lastElementChild!.innerHTML = time <= 0 ? "" : `счёт ${spent[k]!.toFixed(0)} мс<br>` + (n > 1 ? `кусков ${n}, большой ${(core.largest(k) * 100).toFixed(0)} %` : dent > 0.3 && k !== 3 ? `вмятина ${dent.toFixed(1)} мм` : "цел");
    });
    find("time").textContent = !running ? "" : Number.isNaN(spare) ? "шар летит" : spare >= 0 ? `готово за ${spare.toFixed(0)} мс до удара; счёт в кадре до ${worst.toFixed(0)} мс` : `опоздал на ${(-spare).toFixed(0)} мс; счёт в кадре до ${worst.toFixed(0)} мс`;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
