// Composition root: the only place that knows which implementations are used.
import flow from "../../build/flow.wasm";
import stiff from "../../build/stiff.wasm";
import type { Stage } from "./application/ports.ts";
import { ropeStage } from "./application/ropeStage.ts";
import { stage } from "./application/stage.ts";
import type { Scene, SceneId } from "./domain/scene.ts";
import { scenes } from "./domain/scene.ts";
import type { StiffBody, Tool } from "./domain/stiff.ts";
import { steel } from "./domain/stiff.ts";
import type { Vector } from "./domain/vector.ts";
import { ropeShapes, ropeStuffs } from "./infrastructure/ropeShapes.ts";
import { FlowEngine } from "./infrastructure/flowEngine.ts";
import { StiffEngine } from "./infrastructure/stiffEngine.ts";
import { StiffRenderer } from "./infrastructure/stiffRenderer.ts";
import { Controls } from "./ui/controls.ts";
import { OrbitCamera } from "./ui/orbitCamera.ts";

const canvas = document.querySelector<HTMLCanvasElement>("#view")!;
const controls = new Controls(document);

async function start(): Promise<void> {
  const gl = canvas.getContext("webgl2", { antialias: false, alpha: false, powerPreference: "high-performance" });
  if (!gl || !gl.getExtension("EXT_color_buffer_float")) throw new Error("Нужен браузер с WebGL 2");
  const stiffEngine = await StiffEngine.create(stiff);
  const flowEngine = await FlowEngine.create(flow);
  const stiffRenderer = new StiffRenderer(gl, canvas);
  const camera = new OrbitCamera();

  const makeBall = (centre: Vector, radius: number, velocity: Vector, tool: Tool | null): StiffBody => ({ stuff: tool?.ball?.stuff ?? steel, shape: { kind: "ball", radius }, centre, velocity, temperature: tool?.ball?.temperature ?? 293 });
  const make = (id: SceneId): Stage => {
    const scene: Scene = scenes[id];
    if (scene.kind === "rope") return ropeStage(scene, performance, (picture, view) => stiffRenderer.draw(scene, ropeShapes(picture), ropeStuffs, view));
    if (scene.kind === "flow") return stage(scene, {
      tools: scene.tools ?? [], hands: flowEngine, engine: flowEngine, clock: performance, stepsPerSlice: 1, ball: scene.ball ?? { radius: 0.03, speed: 3 }, makeBall,
      draw: (s, view) => stiffRenderer.draw(s, flowEngine.shapes(), flowEngine.stuffs(), view),
    });
    return stage(scene, {
          tools: scene.tools ?? [], hands: stiffEngine, engine: stiffEngine, clock: performance, stepsPerSlice: 1, ball: scene.ball ?? { radius: scene.waterCell ? 0.06 : 0.1, speed: scene.waterCell ? 6 : 11 },
          makeBall,
          draw: (s, view) => stiffRenderer.draw(s, stiffEngine.shapes(), stiffEngine.stuffs(), view),
        });
  };

  let current = make("blow"), showing = false;
  const open = (id: SceneId) => {
    current = make(id);
    current.load();
    camera.frame(scenes[id].vessel);
    const scene = scenes[id];
    showing = "space" in scene && scene.space;
    controls.show(id, scene.hint, showing || stiffRenderer.lamp);
    controls.offer(current.tools.map((t) => ({ title: t.title, once: "freeze" in t || "bath" in t })));
  };
  controls.onScene = open;
  controls.onLight = (lamp) => { stiffRenderer.lamp = lamp; controls.darken(showing || lamp); };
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
  let last = performance.now(), drawn = 0;
  const frame = (now: number) => {
    const start = performance.now();
    current.tick((now - last) / 1000);
    const counted = performance.now() - start;
    controls.report(now - last, counted, drawn, current.pace, current.count(), current.note());
    last = now;
    const from = performance.now();
    current.draw(camera);
    drawn = performance.now() - from;
    requestAnimationFrame(frame);
  };
  requestAnimationFrame(frame);
}

start().catch((error: unknown) => controls.say(error instanceof Error ? error.message : String(error)));
