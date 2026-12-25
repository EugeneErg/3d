import { hang } from "../domain/rope.ts";
import type { RopeScene } from "../domain/scene.ts";
import type { Vector } from "../domain/vector.ts";
import { add, cross, dot, scale, unit } from "../domain/vector.ts";
import type { Stage, Stopwatch, View } from "./ports.ts";

/** What the rope looks like now. */
export interface RopePicture {
  readonly points: readonly Vector[];
  readonly ends: readonly [Vector, Vector];
  readonly planet: { readonly centre: Vector; readonly radius: number } | null;
}

const number = (x: number, digits: number) => x.toFixed(digits).replace(".", ",");

/** Drag the ends, change the length or the planet: the shape at rest is found anew at once. */
export function ropeStage(scene: RopeScene, clock: Stopwatch, draw: (picture: RopePicture, view: View) => void): Stage {
  const tools = [{ title: "Длиннее" }, { title: "Короче" }, { title: "Маленькая планета" }] as const;
  let ends: [Vector, Vector] = [scene.from, scene.to], length = scene.length, held = -1, tool: number | null = null, small = false;
  let points: readonly Vector[] = [], tension: readonly [number, number] = [0, 0], spent = 0;

  /** Accepts the change only if the rope can hang so without lying on the floor or on the planet. */
  const settle = (next: [Vector, Vector], long: number): boolean => {
    const straight = Math.hypot(...add(next[1], scale(next[0], -1))), fit = Math.max(long, straight * 1.001);
    const start = clock.now(), h = hang({ from: next[0], to: next[1], length: fit, line: scene.line }, small ? scene.small : scene.planets[0]!);
    spent = clock.now() - start;
    if (!h || (small ? h.lowest < scene.small.radius + 0.015 : h.points.some((p) => p[1] < 0.015))) return false;
    ({ points, tension } = h);
    ends = next;
    length = fit;
    return true;
  };
  const load = () => {
    small = false;
    tool = null;
    settle([scene.from, scene.to], scene.length);
  };
  return {
    pace: 1,
    tools,
    load,
    use: (n) => {
      tool = n;
      const before = small;
      small = n === 2 || (small && n !== null);
      if (small === before) return;
      // The longest rope, not longer than now, that hangs clear of the new planet.
      for (const at of [ends, [scene.from, scene.to] as [Vector, Vector]])
        for (let long = length; long > 0.3; long *= 0.98) if (settle(at, long)) return;
    },
    tick: (elapsed) => {
      if (tool === 0) settle(ends, length + elapsed * 0.35);
      if (tool === 1) settle(ends, length - elapsed * 0.35);
    },
    count: () => 1,
    note: () => `длина ${number(length, 2)} м · натяжение ${number(tension[0], 1)} и ${number(tension[1], 1)} Н · найдено за ${number(spent, 2)} мс`,
    strike: () => true,
    grab: (from, ray) => {
      held = ends.findIndex((p) => {
        const m = add(p, scale(from, -1)), t = dot(m, ray);
        return t > 0 && Math.hypot(...add(m, scale(ray, -t))) < 0.09;
      });
      return held >= 0;
    },
    drag: (from, ray) => {
      // The end moves in the plane that faces the viewer.
      const p = ends[held];
      if (!p) return;
      const flat = unit([ray[0], 0, ray[2]]), t = dot(add(p, scale(from, -1)), flat) / Math.max(0.05, dot(ray, flat));
      const to = add(from, scale(ray, t)).map((v, a) => Math.min(scene.vessel[a]! - 0.05, Math.max(0.05, v))) as unknown as Vector;
      const next: [Vector, Vector] = held ? [ends[0], to] : [to, ends[1]];
      if (Math.hypot(...add(next[0], scale(next[1], -1))) > 0.1) settle(next, length);
    },
    draw: (view) => draw({ points, ends, planet: small ? scene.small : null }, view),
  };
}

/** Directions across the rope at every point, turning as little as possible from one to the next. */
export function across(points: readonly Vector[]): readonly (readonly [Vector, Vector])[] {
  return points.map((p, i) => {
    const t = unit(add(points[Math.min(i + 1, points.length - 1)]!, scale(points[Math.max(i - 1, 0)]!, -1))), a = unit(cross(t, Math.abs(t[2]) < 0.9 ? [0, 0, 1] : [1, 0, 0]));
    void p;
    return [a, cross(t, a)] as const;
  });
}
