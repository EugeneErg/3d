// Два одинаковых столба под одним ударом: слева прежний мир, справа нынешний. Миры независимы, картинка и камера общие.
import was from "../../../build/strike-was.wasm";
import now from "../../../build/strike-now.wasm";
import { stage } from "../../../web/src/application/stage.ts";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { StiffBody, Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, steel } from "../../../web/src/domain/stiff.ts";
import type { Vector } from "../../../web/src/domain/vector.ts";
import { StiffEngine } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";

interface Count { piecesOf(stuff: number): number; largestOf(stuff: number): number }
const half: Vector = [0.09, 0.32, 0.12], radius = 0.1;
const scene = {
  kind: "stiff", title: "Удар", hint: "", vessel: [1, 1.1, 1.2], heatPace: 1, pools: [],
  planets: [{ centre: [0.5, -6.371e6, 0.6], pull: 3.986e14 }],
  bodies: [{ stuff: granite, shape: { kind: "box", half }, centre: [0.5, half[1], 0.45], temperature: 293 }],
} as unknown as StiffScene;
const makeBall = (centre: Vector, r: number, velocity: Vector): StiffBody => ({ stuff: steel, shape: { kind: "ball", radius: r }, centre, velocity, temperature: 293 });
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;
const camera = new OrbitCamera(), perPixel = 0.006;  // рад
let speed = 11, slow = false, high = 0;  // high – на сколько выше середины бьёт шар, м

async function side(binary: Uint8Array, name: string) {
  const canvas = find<HTMLCanvasElement>(`${name}-view`), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const engine = await StiffEngine.create(binary), inside = engine as unknown as { core: Count; known: Map<Stuff, number> };
  const renderer = new StiffRenderer(gl, canvas);
  const show = stage(scene, { tools: [], engine, clock: performance, stepsPerSlice: 1, ball: { radius, speed: 11 }, makeBall, draw: (s, view) => renderer.draw(s, engine.shapes(), engine.stuffs(), view) });
  let worst = 0;
  const open = (): void => { show.load(); worst = 0; };
  open();
  return {
    canvas, open,
    strike: (): void => { worst = 0; engine.add(makeBall([0.5, half[1] + high, 0.45 + half[2] + radius + 0.2], radius, [0, 0, -speed])); },
    frame: (passed: number): void => {
      const from = performance.now();
      show.tick(passed);
      worst = Math.max(worst, performance.now() - from);
      show.draw(camera);
      const id = inside.known.get(granite)!, count = inside.core.piecesOf(id);
      find(`${name}-text`).textContent = `${count === 1 ? "цел" : `кусков ${count}, самый большой ${Math.round(100 * inside.core.largestOf(id))} %`}; ${worst.toFixed(0)} мс`;
    },
  };
}
async function start(): Promise<void> {
  const sides = [await side(was, "was"), await side(now, "now")];
  camera.frame(scene.vessel);
  camera.zoom(0.72);
  find("strike").onclick = () => sides.forEach((s) => s.strike());
  find("again").onclick = () => { high = (((high * 100 + 5) * 7 + 3) % 11 - 5) / 100; sides.forEach((s) => s.open()); };
  find("slow").onclick = () => { slow = !slow; find("slow").setAttribute("aria-pressed", String(slow)); };
  find<HTMLSelectElement>("speed").onchange = (e) => { speed = Number((e.target as HTMLSelectElement).value); };
  for (const { canvas } of sides) {
    const fingers = new Map<number, PointerEvent>();
    canvas.onpointerdown = (e) => { fingers.set(e.pointerId, e); canvas.setPointerCapture(e.pointerId); };
    canvas.onpointermove = (e) => {
      const old = fingers.get(e.pointerId);
      if (!old) return;
      const second = [...fingers.values()].find((f) => f.pointerId !== e.pointerId);
      if (second) camera.zoom(Math.hypot(old.clientX - second.clientX, old.clientY - second.clientY) / Math.max(1, Math.hypot(e.clientX - second.clientX, e.clientY - second.clientY)));
      else camera.turn((e.clientX - old.clientX) * perPixel, (e.clientY - old.clientY) * perPixel);
      fingers.set(e.pointerId, e);
    };
    canvas.onpointercancel = canvas.onpointerup = (e) => { fingers.delete(e.pointerId); };
    canvas.onwheel = (e) => { e.preventDefault(); camera.zoom(Math.exp(e.deltaY * 0.001)); };
  }
  let last = performance.now();
  const frame = (t: number): void => {
    const passed = Math.min((t - last) / 1000, 0.1) * (slow ? 0.1 : 1);
    last = t;
    for (const s of sides) s.frame(passed);
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}
start().catch((e: unknown) => { find("was-text").textContent = e instanceof Error ? e.message : String(e); });
