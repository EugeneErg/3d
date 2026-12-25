import type { AnyScene } from "../domain/scene.ts";
import type { Vector } from "../domain/vector.ts";
import { add, scale } from "../domain/vector.ts";
import type { Hands, MatterEngine, Stage, Stopwatch, View } from "./ports.ts";
import { Simulation } from "./simulation.ts";

export interface Parts<Scene, Body, Tool> {
  readonly tools: readonly Tool[];
  readonly hands?: Hands<Tool>;
  readonly engine: MatterEngine<Scene, Body>;
  readonly clock: Stopwatch;
  readonly stepsPerSlice: number;
  readonly ball: { readonly radius: number; readonly speed: number };
  makeBall(centre: Vector, radius: number, velocity: Vector): Body;
  draw(scene: Scene, view: View): void;
}

export function stage<Scene extends AnyScene & { readonly bodies: readonly Body[] }, Body, Tool extends { readonly title: string; readonly jet?: object; readonly wind?: object }>(scene: Scene, parts: Parts<Scene, Body, Tool>): Stage {
  const { engine, ball } = parts, simulation = new Simulation<Scene, Body>(engine, parts.clock, 24, parts.stepsPerSlice);
  let tool: Tool | null = null;
  return {
    tools: parts.tools,
    use: (n) => {
      tool = n === null ? null : parts.tools[n]!;
      parts.hands?.use(tool);
    },
    get pace() { return simulation.pace; },
    load: () => simulation.load(scene),
    tick: (elapsed) => simulation.tick(elapsed),
    count: () => engine.count(),
    note: () => engine.note?.() ?? null,
    strike: (from, ray) => {
      const hit = engine.pick(from, ray);
      if (!hit) return true;
      if (tool?.jet || tool?.wind) { parts.hands?.aim(hit, ray); return true; }
      const start = add(hit, scale(ray, -0.45));
      const inside = start.map((v, a) => Math.min(scene.vessel[a]! - ball.radius - 0.01, Math.max(ball.radius + 0.01, v))) as unknown as Vector;
      return engine.add(parts.makeBall(inside, ball.radius, scale(ray, ball.speed)));
    },
    draw: (view) => parts.draw(scene, view),
  };
}
