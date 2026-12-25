import { across, type RopePicture } from "../application/ropeStage.ts";
import type { Stuff } from "../domain/stiff.ts";
import { granite, steel } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { add, scale } from "../domain/vector.ts";
import { ballSize, cornerSize, type Shapes } from "./stiffEngine.ts";

const hemp: Stuff = { name: "Верёвка", look: "rope", color: [0.78, 0.62, 0.38], density: 1300, young: 1e9, friction: 0.6, bounce: 0, heatCapacity: 1300, conductivity: 0.05 };
export const ropeStuffs: readonly Stuff[] = [hemp, steel, granite];
const radius = 0.011, sides = 10;

/** A round tube along the rope, a steel knob at each end, and the planet if there is one. */
export function ropeShapes(picture: RopePicture): Shapes {
  const { points } = picture, frame = across(points), corners = new Float32Array(Math.max(0, points.length - 1) * sides * 6 * cornerSize);
  const rim = (i: number, k: number): Vector => {
    const a = (k / sides) * Math.PI * 2, [u, v] = frame[i]!;
    return add(scale(u, Math.cos(a)), scale(v, Math.sin(a)));
  };
  let o = 0, along = 0;
  for (let i = 0; i + 1 < points.length; i++) {
    const step = Math.hypot(...add(points[i + 1]!, scale(points[i]!, -1)));
    for (let k = 0; k < sides; k++)
      for (const [e, c] of [[0, 0], [1, 0], [1, 1], [0, 0], [1, 1], [0, 1]] as const) {
        const n = rim(i + e, k + c);
        corners.set([...add(points[i + e]!, scale(n, radius)), ...n, along + step * e, (k + c) / sides * Math.PI * 2 / 3, 0, 0, 293], o);
        o += cornerSize;
      }
    along += step;
  }
  const balls = [...picture.ends.map((p) => [...p, 0.032, 1, 0, 0, 0, 1, 293]), ...(picture.planet ? [[...picture.planet.centre, picture.planet.radius, 1, 0, 0, 0, 2, 293]] : [])];
  return { corners, balls: Float32Array.from(balls.flat()), drops: new Float32Array(), dropSize: ballSize };
}
