// Два одинаковых столба под одним ударом: слева ломает старый способ, справа новый. Полёт, касания и картинка общие.
import binary from "../../../build/strike.wasm";
import { stage } from "../../../web/src/application/stage.ts";
import type { StiffScene } from "../../../web/src/domain/scene.ts";
import type { StiffBody, Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, steel } from "../../../web/src/domain/stiff.ts";
import type { Vector } from "../../../web/src/domain/vector.ts";
import { StiffEngine } from "../../../web/src/infrastructure/stiffEngine.ts";
import { StiffRenderer } from "../../../web/src/infrastructure/stiffRenderer.ts";
import { OrbitCamera } from "../../../web/src/ui/orbitCamera.ts";

interface Fresh {
  breakAnew(stuff: number, young: number, tears: number, tough: number, rubs: number, spread: number, size: number, seed: number): void;
  crackWork(): number; piecesOf(stuff: number): number; largestOf(stuff: number): number;
}
const other: Stuff = { ...granite, name: "Гранит, новый способ" };
const half: Vector = [0.09, 0.32, 0.12], places = [0.45, 1.15] as const, spread = 11, block = 0.045;
const pillar = (stuff: Stuff, x: number): StiffBody => ({ stuff, shape: { kind: "box", half }, centre: [x, half[1], 0.45], temperature: 293 });
const scene = {
  kind: "stiff", title: "Удар", hint: "", vessel: [1.6, 1.1, 1.4], heatPace: 1, pools: [],
  planets: [{ centre: [0.8, -6.371e6, 0.55], pull: 3.986e14 }], bodies: [pillar(granite, places[0]), pillar(other, places[1])],
} as unknown as StiffScene;
const ball = { radius: 0.1, speed: 11 };
const find = <T extends HTMLElement>(id: string): T => document.getElementById(id) as T;

async function start(): Promise<void> {
  const canvas = find<HTMLCanvasElement>("view"), gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl?.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const engine = await StiffEngine.create(binary), inside = engine as unknown as { core: Fresh; known: Map<Stuff, number> };
  const renderer = new StiffRenderer(gl, canvas), camera = new OrbitCamera();
  const makeBall = (centre: Vector, radius: number, velocity: Vector): StiffBody => ({ stuff: steel, shape: { kind: "ball", radius }, centre, velocity, temperature: 293 });
  const show = stage(scene, { tools: [], engine, clock: performance, stepsPerSlice: 1, ball, makeBall, draw: (s, view) => renderer.draw(s, engine.shapes(), engine.stuffs(), view) });
  let seed = 77123, slow = false;
  const open = (): void => {
    show.load();
    inside.core.breakAnew(inside.known.get(other)!, granite.young, granite.tensile!, granite.toughness!, granite.friction, spread, block, seed += 7919);
  };
  open();
  camera.frame(scene.vessel);
  find("strike").onclick = () => { places.forEach((x, k) => engine.add(makeBall([x, half[1], 0.85 + 0.4 * k], ball.radius, [0, 0, -ball.speed]))); };  // мир за один шаг ломает одно тело, поэтому второй шар летит чуть позже
  find("again").onclick = open;
  find("slow").onclick = () => { slow = !slow; find("slow").setAttribute("aria-pressed", String(slow)); };
  const fingers = new Map<number, PointerEvent>();
  let moved = 0;
  canvas.onpointerdown = (e) => { if (!fingers.size) moved = 0; fingers.set(e.pointerId, e); canvas.setPointerCapture(e.pointerId); };
  canvas.onpointermove = (e) => {
    const was = fingers.get(e.pointerId);
    if (!was) return;
    const second = [...fingers.values()].find((f) => f.pointerId !== e.pointerId);
    if (second) camera.zoom(Math.hypot(was.clientX - second.clientX, was.clientY - second.clientY) / Math.max(1, Math.hypot(e.clientX - second.clientX, e.clientY - second.clientY)));
    else camera.turn(e.clientX - was.clientX, e.clientY - was.clientY);
    moved += Math.hypot(e.clientX - was.clientX, e.clientY - was.clientY);
    fingers.set(e.pointerId, e);
  };
  canvas.onpointercancel = canvas.onpointerup = (e) => {
    const tap = fingers.size === 1 && moved < 8 && e.type === "pointerup";
    fingers.delete(e.pointerId);
    if (tap) show.strike(camera.position, camera.ray((e.clientX / canvas.clientWidth) * 2 - 1, 1 - (e.clientY / canvas.clientHeight) * 2, canvas.clientWidth / canvas.clientHeight));
  };
  canvas.onwheel = (e) => { e.preventDefault(); camera.zoom(Math.exp(e.deltaY * 0.001)); };
  const tell = (stuff: Stuff): string => { const n = inside.known.get(stuff)!, count = inside.core.piecesOf(n); return count === 1 ? "цел" : `кусков ${count}, самый большой ${Math.round(100 * inside.core.largestOf(n))} %`; };
  let last = performance.now();
  const frame = (now: number): void => {
    show.tick(((now - last) / 1000) * (slow ? 0.1 : 1));
    last = now;
    show.draw(camera);
    find("old").textContent = tell(granite);
    find("new").textContent = `${tell(other)}${inside.core.crackWork() > 0 ? `, трещины ${inside.core.crackWork().toFixed(0)} Дж` : ""}`;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}
start().catch((e: unknown) => { find("old").textContent = e instanceof Error ? e.message : String(e); });
