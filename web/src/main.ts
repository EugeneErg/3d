// Composition root: the only place that knows which implementations are used.
import binary from "../../build/matter.wasm";
import { Simulation } from "./application/simulation.ts";
import type { SceneId } from "./domain/scene.ts";
import { ball, scenes } from "./domain/scene.ts";
import { hardened } from "./domain/substance.ts";
import { add, scale } from "./domain/vector.ts";
import { WasmEngine } from "./infrastructure/wasmEngine.ts";
import { WebglRenderer } from "./infrastructure/webglRenderer.ts";
import { Controls } from "./ui/controls.ts";
import { OrbitCamera, pick } from "./ui/orbitCamera.ts";

const canvas = document.querySelector<HTMLCanvasElement>("#view")!;
const controls = new Controls(document);

async function start(): Promise<void> {
  const engine = await WasmEngine.create(binary);
  const simulation = new Simulation(engine, performance);
  const renderer = new WebglRenderer(canvas);
  let scene: (typeof scenes)[SceneId] = scenes.row;
  const camera = new OrbitCamera();

  const open = (id: SceneId) => {
    scene = scenes[id];
    simulation.load(scene);
    camera.frame(scene.vessel);
    controls.show(id, scene.hint);
  };

  controls.onScene = open;
  controls.onTurn = (dx, dy) => camera.turn(dx, dy);
  controls.onZoom = (factor) => camera.zoom(factor);
  controls.onTap = (x, y) => {
    const { count, data } = simulation.pieces();
    const ray = camera.ray(x, y, canvas.clientWidth / canvas.clientHeight);
    const hit = pick(camera.position, ray, count, data, scene.grain);
    if (!hit) return;
    const radius = 0.1, inside = (v: number, size: number) => Math.min(size - radius - 0.02, Math.max(radius + 0.02, v));
    const from = add(hit, scale(ray, -0.45)), [w, h, d] = scene.vessel;
    const body = ball(hardened, [inside(from[0], w), inside(from[1], h), inside(from[2], d)], radius, scale(ray, 5));
    if (!simulation.throw(body)) controls.say("Больше не помещается: начните сцену заново");
  };

  open("row");
  let last = performance.now();
  const frame = (now: number) => {
    simulation.tick((now - last) / 1000);
    controls.report(1000 / Math.max(1, now - last), simulation.pace, simulation.pieces().count);
    last = now;
    renderer.draw(scene, simulation.pieces(), engine.substances(), camera);
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((error: unknown) => controls.say(error instanceof Error ? error.message : String(error)));
