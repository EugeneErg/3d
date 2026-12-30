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
  open(speed: number, fine: number, rough: number, dice: number): void; run(k: number, until: number, steps: number): number;
  pieces(k: number): number; largest(k: number): number; dented(k: number): number; high(k: number): number;
  corners(): number; drawCorners(only: number, sliced: number): number; balls(): number; drawBalls(only: number): number;
}
const names = ["Гранит", "Железо", "Свинец", "Резина"], stuffs: Stuff[] = [granite, iron, lead, rubber, steel];
const scene = { kind: "stiff", title: "", hint: "", vessel: [0.6, 0.3, 0.6], heatPace: 1, pools: [], bodies: [], planets: [] } as unknown as StiffScene;
const end = 0.03, perFrame = 1e-4, budget = 22, fine = 0.012, rough = 0.02;  // с; с на кадр; мс счёта на кадр; м под шаром и вдали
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
  let speed = 10, running = false, time = 0, next = 0, dice = 77123;
  const open = (): void => { core.open(speed, fine, rough, dice); running = false; time = next = 0; spent.fill(0); };
  open();
  find("strike").onclick = () => { if (time > 0) { dice += 7919; open(); } running = true; };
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

  const frame = (): void => {
    if (running) {
      // Всем кубам одно время. Не успели за кадр – время просто идёт медленнее.
      const from = performance.now();
      if (next <= time) next = Math.min(end, time + (time < 0.0012 ? perFrame / 8 : perFrame));
      let all = false;
      while (!all && performance.now() - from < budget) all = names.map((_, k) => { const t = performance.now(), there = core.run(k, next, 100); spent[k]! += performance.now() - t; return there; }).every(Boolean);
      if (all) time = next;
      if (time >= end) running = false;
    }
    const view = (at: number, length: number) => new Float32Array(core.memory.buffer, at, length);
    const shapes = { corners: view(core.corners(), core.drawCorners(one, one >= 0 && cut ? 1 : 0) * 11), balls: view(core.balls(), bare ? 0 : core.drawBalls(one) * ballSize), drops: new Float32Array(), dropSize: 1 } as unknown as Shapes;
    renderer.draw(scene, shapes, stuffs, camera);
    const w = canvas.clientWidth, h = canvas.clientHeight, [sx, sy] = camera.spread(w / h), eye = camera.position, dot = (a: readonly number[], b: readonly number[]) => a[0]! * b[0]! + a[1]! * b[1]! + a[2]! * b[2]!;
    labels.forEach((p, k) => {
      const [x, z] = place(k), d = [x - eye[0], -0.012 - eye[1], z + 0.07 - eye[2]], far = dot(d, camera.forward);
      p.style.transform = `translate(-50%,0) translate(${(w / 2) * (1 + dot(d, camera.right) / far / sx)}px,${(h / 2) * (1 - dot(d, camera.up) / far / sy)}px)`;
      p.hidden = one >= 0 && one !== k;
      const n = core.pieces(k), high = core.high(k) * 1000, dent = core.dented(k) * 1000;
      p.lastElementChild!.innerHTML = time === 0 ? "" : `счёт ${spent[k]!.toFixed(0)} мс<br>` + (n > 1 ? `кусков ${n}, большой ${(core.largest(k) * 100).toFixed(0)} %` : dent > 0.3 && k !== 3 ? `вмятина ${dent.toFixed(1)} мм` : `высота ${high.toFixed(0)} мм`);
    });
    find("time").textContent = `${(time * 1000).toFixed(2)} мс`;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((e: unknown) => { find("time").textContent = e instanceof Error ? e.message : String(e); });
