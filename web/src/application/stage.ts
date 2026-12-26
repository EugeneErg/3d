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
  makeBall(centre: Vector, radius: number, velocity: Vector, tool: Tool | null): Body;
  draw(scene: Scene, view: View): void;
}

export function stage<Scene extends AnyScene & { readonly bodies: readonly Body[] }, Body, Tool extends { readonly title: string; readonly jet?: object; readonly wind?: object; readonly torch?: true; readonly freeze?: number; readonly bath?: number; readonly ball?: { readonly radius: number; readonly speed: number } }>(scene: Scene, parts: Parts<Scene, Body, Tool>): Stage {
  const { engine } = parts, simulation = new Simulation<Scene, Body>(engine, parts.clock, 24, parts.stepsPerSlice);
  let tool: Tool | null = null;
  return {
    tools: parts.tools,
    use: (n) => {
      const next = n === null ? null : parts.tools[n]!;
      parts.hands?.use(next);
      if (next?.freeze === undefined && next?.bath === undefined) tool = next;  // a wish is over at once, what was on stays on
    },
    get pace() { return simulation.pace; },
    load: () => simulation.load(scene),
    tick: (elapsed) => simulation.tick(elapsed),
    count: () => engine.count(),
    note: () => engine.note?.() ?? null,
    strike: (from, ray) => {
      const hit = engine.pick(from, ray);
      if (!hit) return true;
      if (tool?.jet || tool?.wind || tool?.torch) { parts.hands?.aim(hit, ray); return true; }
      const ball = tool?.ball ?? parts.ball, start = add(hit, scale(ray, -0.45));
      const inside = start.map((v, a) => Math.min(scene.vessel[a]! - ball.radius - 0.01, Math.max(ball.radius + 0.01, v))) as unknown as Vector;
      return engine.add(parts.makeBall(inside, ball.radius, scale(ray, ball.speed), tool));
    },
    draw: (view) => parts.draw(scene, view),
  };
}
