// Composition root: the only place that knows which implementations are used.
import soft from "../../build/matter.wasm";
import stiff from "../../build/stiff.wasm";
import type { Stage } from "./application/ports.ts";
import { ropeStage } from "./application/ropeStage.ts";
import { stage } from "./application/stage.ts";
import type { Scene, SceneId } from "./domain/scene.ts";
import { ball, scenes } from "./domain/scene.ts";
import { steel } from "./domain/stiff.ts";
import { hardened } from "./domain/substance.ts";
import { ropeShapes, ropeStuffs } from "./infrastructure/ropeShapes.ts";
import { StiffEngine } from "./infrastructure/stiffEngine.ts";
import { StiffRenderer } from "./infrastructure/stiffRenderer.ts";
import { WasmEngine } from "./infrastructure/wasmEngine.ts";
import { WebglRenderer } from "./infrastructure/webglRenderer.ts";
import { Controls } from "./ui/controls.ts";
import { OrbitCamera } from "./ui/orbitCamera.ts";

const canvas = document.querySelector<HTMLCanvasElement>("#view")!;
const controls = new Controls(document);

async function start(): Promise<void> {
  const gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl || !gl.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const [softEngine, stiffEngine] = await Promise.all([WasmEngine.create(soft), StiffEngine.create(stiff)]);
  const softRenderer = new WebglRenderer(gl, canvas), stiffRenderer = new StiffRenderer(gl, canvas);
  const camera = new OrbitCamera();

  const make = (id: SceneId): Stage => {
    const scene: Scene = scenes[id];
    if (scene.kind === "rope") return ropeStage(scene, performance, (picture, view) => stiffRenderer.draw(scene, ropeShapes(picture), ropeStuffs, view));
    return scene.kind === "soft"
      ? stage(scene, {
          tools: [], engine: softEngine, clock: performance, stepsPerSlice: 8, ball: { radius: 0.1, speed: 5 },
          makeBall: (centre, radius, velocity) => ball(hardened, centre, radius, velocity),
          draw: (s, view) => softRenderer.draw(s, softEngine.pieces(), softEngine.substances(), view),
        })
      : stage(scene, {
          tools: scene.tools ?? [], hands: stiffEngine, engine: stiffEngine, clock: performance, stepsPerSlice: 1, ball: { radius: scene.waterCell ? 0.06 : 0.1, speed: scene.waterCell ? 6 : 11 },
          makeBall: (centre, radius, velocity) => ({ stuff: steel, shape: { kind: "ball" as const, radius }, centre, velocity }),
          draw: (s, view) => stiffRenderer.draw(s, stiffEngine.shapes(), stiffEngine.stuffs(), view),
        });
  };

  let current = make("blow");
  const open = (id: SceneId) => {
    current = make(id);
    current.load();
    camera.frame(scenes[id].vessel);
    const scene = scenes[id];
    controls.show(id, scene.hint, "space" in scene && scene.space);
    controls.offer(current.tools.map((t) => t.title));
  };
  controls.onScene = open;
  controls.onTool = (tool) => current.use(tool);
  controls.onTurn = (dx, dy) => camera.turn(dx, dy);
  controls.onZoom = (factor) => camera.zoom(factor);
  const ray = (x: number, y: number) => camera.ray(x, y, canvas.clientWidth / canvas.clientHeight);
  controls.onGrab = (x, y) => current.grab?.(camera.position, ray(x, y)) ?? false;
  controls.onDrag = (x, y) => current.drag?.(camera.position, ray(x, y));
  controls.onTap = (x, y) => {
    if (!current.strike(camera.position, ray(x, y))) controls.say("Больше не помещается: начните сцену заново");
  };

  open("blow");
  let last = performance.now();
  const frame = (now: number) => {
    current.tick((now - last) / 1000);
    controls.report(1000 / Math.max(1, now - last), current.pace, current.count(), current.note());
    last = now;
    current.draw(camera);
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((error: unknown) => controls.say(error instanceof Error ? error.message : String(error)));
