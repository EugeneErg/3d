import type { Vector } from "../domain/vector.ts";

/** The point closest to the viewer among those the ray passes within `reach` of. */
export function nearest(from: Vector, ray: Vector, count: number, data: Float32Array, stride: number, reach: number | ((i: number) => number)): Vector | null {
  let best = Infinity, found: Vector | null = null;
  for (let i = 0; i < count; i++) {
    const o = i * stride, x = data[o]! - from[0], y = data[o + 1]! - from[1], z = data[o + 2]! - from[2];
    const t = x * ray[0] + y * ray[1] + z * ray[2], r = typeof reach === "number" ? reach : reach(i);
    if (t > 0 && t < best && x * x + y * y + z * z - t * t < r * r) { best = t; found = [data[o]!, data[o + 1]!, data[o + 2]!]; }
  }
  return found;
}
