import type { Vector } from "./vector.ts";
import { add, cross, dot, scale, unit } from "./vector.ts";

/**
 * A rope at rest between two points, found at once instead of waiting until a simulation calms down.
 *
 * Gravity pulls towards the centre of a planet and weakens as 1/r^2. Two things stay the same along the rope:
 * tension minus the weight above, T = m (K - GM / r), and the moment about the centre, T r cos(slope).
 * Solving them gives, with r the distance to the centre and s the length from the lowest point,
 *
 *     r = q + a cosh t,   s = a sinh t,   angle = integral of a dt / (q + a cosh t),
 *
 * the usual catenary wrapped around the planet; far from the planet it is the usual catenary itself.
 * Both ends and the length leave one equation with one unknown: how much t the rope spans.
 */
export interface Rope {
  readonly from: Vector;
  readonly to: Vector;
  readonly length: number;
  /** kg per metre. */
  readonly line: number;
}
export interface Hanging {
  readonly points: readonly Vector[];
  /** Newtons, at both ends. */
  readonly tension: readonly [number, number];
  /** Smallest distance to the centre of the planet. */
  readonly lowest: number;
}

/** The angle swept from the lowest point to t: the integral above, in closed form. */
function swept(t: number, a: number, q: number): number {
  const h = Math.tanh(t / 2);
  if (q > a) return ((2 * a) / Math.sqrt((q - a) * (q + a))) * Math.atanh(Math.sqrt((q - a) / (q + a)) * h);
  return ((2 * a) / Math.sqrt((a - q) * (a + q))) * Math.atan(Math.sqrt((a - q) / (a + q)) * h);
}

/** Null when no hanging shape exists. */
export function hang(rope: Rope, planet: { readonly centre: Vector; readonly pull: number }, pieces = 96): Hanging | null {
  const p = add(rope.from, scale(planet.centre, -1)), o = add(rope.to, scale(planet.centre, -1));
  const r1 = Math.hypot(...p), r2 = Math.hypot(...o), out = unit(p), side = unit(cross(cross(p, o), p));
  const angle = Math.atan2(Math.hypot(...cross(p, o)), dot(p, o)), d = r2 - r1;
  const straight = Math.hypot(...add(rope.to, scale(rope.from, -1))), length = Math.max(rope.length, straight * 1.0002);
  // The difference of heights and the length fix the middle of the range of t, and `a` once its width is known.
  const middle = Math.atanh(d / length), chord = Math.sqrt((length - d) * (length + d));
  const shape = (width: number) => {
    const a = chord / (2 * Math.sinh(width / 2)), start = middle - width / 2;
    return { a, start, q: r1 - a * Math.cosh(start) };
  };
  let low = 1e-6, high = 60;
  for (let i = 0; i < 80; i++) {
    const width = (low + high) / 2, { a, start, q } = shape(width);
    // A wider range of t means a deeper sag and a smaller angle between the ends.
    if (q + a <= 0 || swept(start + width, a, q) - swept(start, a, q) > angle) low = width; else high = width;
  }
  const { a, start, q } = shape(high);
  // Tension would be negative: so long a rope cannot hang here, it falls onto the planet.
  if (q <= 0) return null;
  const width = high, first = swept(start, a, q);
  const s0 = Math.sinh(start), points: Vector[] = [];
  let lowest = Infinity;
  for (let i = 0; i <= pieces; i++) {
    // Equal steps along the rope, not in t.
    const t = Math.asinh(s0 + ((length / a) * i) / pieces), turn = swept(t, a, q) - first;
    const rise = a * (Math.cosh(t) - Math.cosh(start)), r = r1 + rise;
    // from + rise along the start direction + the turn; written so that a planet as big as the Earth does not eat the digits
    const c = -2 * Math.sin(turn / 2) ** 2;
    points.push(add(rope.from, add(scale(out, rise + r * c), scale(side, r * Math.sin(turn)))));
    lowest = Math.min(lowest, r);
  }
  const pull = (t: number, r: number) => (rope.line * planet.pull * a * Math.cosh(t)) / (q * r);
  return { points, tension: [pull(start, r1), pull(start + width, r2)], lowest };
}
