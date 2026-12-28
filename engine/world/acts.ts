import type { Vec3 } from "../math/vector";
import type { Play, Tool } from "./scene";
import { ball, tap } from "./shapes";
import type { Drops, World } from "./world";

/** Что действию нужно знать о сцене. */
type Place = Pick<World, "size" | "gravity" | "kinds"> & Pick<Play, "reach">;

type Of<K extends Tool["kind"]> = Extract<Tool, { kind: K }>;
export type Throw = Of<"throw">; export type Pour = Of<"pour">;
const clamp = (v: Vec3, scene: Place, off: number) => v.map((q, a) => Math.min(scene.reach.high[a]! - off, Math.max(scene.reach.low[a]! + off, q))) as Vec3;

/** Шар, брошенный от глаза eye к точке to. Начинает он под самым верхом, там, где луч взгляда входит в сосуд. */
export function thrown(tool: Throw, scene: Place, eye: Vec3, to: Vec3): Drops {
  const off = tool.radius + scene.size, high = scene.reach.high[1]! - off, t = eye[1] > to[1] ? Math.min(1, Math.max(0, (eye[1] - high) / (eye[1] - to[1]))) : 0;
  const from = clamp([eye[0] + (to[0] - eye[0]) * t, high, eye[2] + (to[2] - eye[2]) * t], scene, off), aim = clamp(to, scene, off);
  const way = aim.map((v, a) => v - from[a]!), far = Math.max(Math.hypot(...way), 1e-6);
  return { ...ball(from, tool.radius, scene.size, way.map(v => v / far * tool.speed) as Vec3), warmth: tool.warmth, made: scene.kinds.indexOf(tool.stuff) };
}

/** Струя над точкой at; саму точку можно вести. */
export function stream(tool: Pour, scene: Place): (frame: number, at: Vec3) => Drops {
  const jet = tap([0, 0, 0], tool.radius, tool.speed, scene.size), off = tool.radius + scene.size;
  return (frame, at) => {
    const drops = jet(frame, scene.gravity), [x, , z] = clamp(at, scene, off), y = scene.reach.high[1] - scene.size;
    for (let p = 0; p < drops.length; p += 6) { drops[p]! += x; drops[p + 1]! += y; drops[p + 2]! += z; }
    return { drops, warmth: tool.warmth, made: scene.kinds.indexOf(tool.stuff) };
  };
}
