import type { Vec3 } from "../math/vector";
import type { Play, Tool } from "./scene";
import { ball, tap } from "./shapes";
import type { Drops, World } from "./world";
import { ballOf } from "../body/solid";
import { thingOf, type Thing } from "./yard";

/** Что действию нужно знать о сцене. */
type Place = Pick<World, "size" | "gravity" | "kinds"> & Pick<Play, "reach">;

type Of<K extends Tool["kind"]> = Extract<Tool, { kind: K }>;
export type Throw = Of<"throw">; export type Pour = Of<"pour">;
const clamp = (v: Vec3, scene: Place, off: number) => v.map((q, a) => Math.min(scene.reach.high[a]! - off, Math.max(scene.reach.low[a]! + off, q))) as Vec3;

/** Где луч из from к to входит во внутренность сосуда: доля пути. */
function enters(from: Vec3, to: Vec3, low: Vec3, high: Vec3): number {
  const gates = from.map((v, a) => { const d = to[a]! - v; return Math.abs(d) < 1e-9 ? 0 : ((d > 0 ? low[a]! : high[a]!) - v) / d; });
  return Math.min(1, Math.max(0, ...gates));
}
/** Откуда и с какой скоростью летит шар, брошенный от глаза eye к точке to. Прямой бросок начинается там, где луч взгляда входит в сосуд, обычный – под самым верхом. */
function flight(tool: Throw, scene: Place, eye: Vec3, to: Vec3): { from: Vec3; speed: Vec3 } {
  const off = tool.radius + scene.size, low = scene.reach.low.map(v => v + off) as Vec3, high = scene.reach.high.map(v => v - off) as Vec3, aim = clamp(to, scene, off);
  const t = tool.straight ? enters(eye, aim, low, high) : eye[1] > to[1] ? Math.min(1, Math.max(0, (eye[1] - high[1]) / (eye[1] - to[1]))) : 0;
  const start = eye.map((v, a) => v + (aim[a]! - v) * t) as Vec3, from = clamp(tool.straight ? start : [start[0], high[1], start[2]], scene, off);
  const way = aim.map((v, a) => v - from[a]!), far = Math.max(Math.hypot(...way), 1e-6);
  return { from, speed: way.map(v => v / far * tool.speed) as Vec3 };
}
/** Брошенный шар частицами. */
export function thrown(tool: Throw, scene: Place, eye: Vec3, to: Vec3): Drops {
  const { from, speed } = flight(tool, scene, eye, to); return { ...ball(from, tool.radius, scene.size, speed), warmth: tool.warmth, made: scene.kinds.indexOf(tool.stuff) };
}
/** Он же телом. */
export function tossed(tool: Throw, scene: Place, eye: Vec3, to: Vec3): Thing {
  const { from, speed } = flight(tool, scene, eye, to); return thingOf(ballOf(tool.radius), tool.stuff, scene.kinds.indexOf(tool.stuff), from, { speed });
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
