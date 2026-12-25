// Reflections by regions: a mirror opens a window into the same scene, seen from an eye thrown back by its plane. Whatever is seen
// there is painted at once, by the same means as everything else, and mirrors seen in it open windows of their own. Each pixel
// is painted once for the window it belongs to, so mirrors broken to pieces cost no more than whole ones. Only pieces too
// small to be worth a window are followed ray by ray.
import type { Stuff } from "../domain/stiff.ts";
import type { Vector } from "../domain/vector.ts";
import { add, cross, dot, scale } from "../domain/vector.ts";
import { cornerSize } from "./stiffEngine.ts";

export interface Seat {
  readonly position: Vector;
  readonly right: Vector;
  readonly up: Vector;
  readonly forward: Vector;
}
/** Silvered triangles that lie in one plane. */
export interface Mirror {
  readonly first: number;
  readonly count: number;
  readonly normal: Vector;
  readonly distance: number;
  readonly area: number;
  /** A ball around it. */
  readonly middle: Vector;
  readonly reach: number;
}
export interface Region {
  readonly seat: Seat;
  /** What lies behind this plane is behind the mirror and is not seen: normal and distance. */
  readonly cut: readonly [number, number, number, number];
  /** Part of the screen it may take, from -1 to 1. */
  readonly window: Window;
  readonly mirror: number;
  readonly depth: number;
  /** Windows that open in it: numbers of regions. */
  readonly inner: number[];
  /** Mirrors too small for a window that may be seen in it. */
  readonly small: number[];
}
type Window = readonly [left: number, bottom: number, right: number, top: number];

const near = 0.05, size = cornerSize * 3;
export const uncut = [0, 0, 0, 1] as const;

/** Splits triangles into ordinary ones and silvered ones, those sorted by plane. */
export function silvered(corners: Float32Array, stuffs: readonly Stuff[]): { readonly plain: Float32Array; readonly silver: Float32Array; readonly mirrors: readonly Mirror[] } {
  if (!stuffs.some((s) => s.look === "mirror")) return { plain: corners, silver: new Float32Array(0), mirrors: [] };
  const planes = new Map<string, { at: number[]; normal: Vector; distance: number; area: number; low: Vector; high: Vector }>(), plain: number[] = [];
  for (let i = 0; i < corners.length; i += size) {
    const p = (k: number, o: number): Vector => [corners[i + k * cornerSize + o]!, corners[i + k * cornerSize + o + 1]!, corners[i + k * cornerSize + o + 2]!];
    if (stuffs[Math.floor(corners[i + 9]! + 0.1)]?.look !== "mirror") { plain.push(i); continue; }
    const r = p(0, 6), across = cross(add(p(1, 6), scale(r, -1)), add(p(2, 6), scale(r, -1))), long = Math.hypot(...across);
    if (long < 1e-9 || Math.abs(dot(r, across)) >= 0.02 * long) { plain.push(i); continue; }  // the edge of the glass
    const normal = p(0, 3), distance = dot(p(0, 0), normal), key = [...normal.map((v) => Math.round(v * 400)), Math.round(distance * 1000)].join();
    const found = planes.get(key);
    const here = [p(0, 0), p(1, 0), p(2, 0)], end = (f: (...v: number[]) => number, was: Vector) => [0, 1, 2].map((a) => f(was[a]!, ...here.map((h) => h[a]!))) as unknown as Vector;
    if (found) { found.at.push(i); found.area += long / 2; found.low = end(Math.min, found.low); found.high = end(Math.max, found.high); }
    else planes.set(key, { at: [i], normal, distance, area: long / 2, low: end(Math.min, here[0]!), high: end(Math.max, here[0]!) });
  }
  const pick = (list: readonly number[]) => { const out = new Float32Array(list.length * size); list.forEach((at, k) => out.set(corners.subarray(at, at + size), k * size)); return out; };
  const mirrors: Mirror[] = [];
  let first = 0;
  for (const { at, normal, distance, area, low, high } of planes.values()) { mirrors.push({ first, count: at.length * 3, normal, distance, area, middle: scale(add(low, high), 0.5), reach: Math.hypot(...add(high, scale(low, -1))) / 2 }); first += at.length * 3; }
  return { plain: pick(plain), silver: pick([...planes.values()].flatMap((g) => g.at)), mirrors };
}

/** Which windows to open, the largest first. The first region is the scene itself. */
export function regions(seat: Seat, spread: readonly [number, number], silver: Float32Array, mirrors: readonly Mirror[], pixels: number, { most = 40, least = 1000 } = {}): Region[] {
  const all: Region[] = [{ seat, cut: uncut, window: [-1, -1, 1, 1], mirror: -1, depth: 0, inner: [], small: [] }];
  const waiting: { from: number; mirror: number; window: Window; area: number }[] = [];
  const look = (from: number) => {
    const r = all[from]!;
    mirrors.forEach((m, mirror) => {
      const high = dot(m.normal, r.seat.position) - m.distance;
      if (mirror === r.mirror || high < 1e-3) return;
      // no larger on the screen than this: seen from its nearest point, at the slant it is seen from
      const v = add(m.middle, scale(r.seat.position, -1)), ahead = dot(v, r.seat.forward), close = Math.max(near, ahead - m.reach);
      if (ahead < -m.reach || dot(r.cut.slice(0, 3) as unknown as Vector, m.middle) + r.cut[3] < -m.reach) return;
      const reach = m.reach / close, x = dot(v, r.seat.right) / Math.max(near, ahead), y = dot(v, r.seat.up) / Math.max(near, ahead), [x0, y0, x1, y1] = r.window;
      if (ahead > m.reach + near && ((x + reach * 1.5) / spread[0] < x0 || (x - reach * 1.5) / spread[0] > x1 || (y + reach * 1.5) / spread[1] < y0 || (y - reach * 1.5) / spread[1] > y1)) return;
      r.small.push(mirror);
      if (ahead > m.reach + near && m.area * Math.min(1, high / Math.max(near, Math.hypot(...v) - m.reach)) / (close ** 2 * spread[0] * spread[1]) * pixels / 4 < least) return;
      const seen = extent(r, spread, silver, m);
      if (seen && seen.area * pixels / 4 >= least) waiting.push({ from, mirror, ...seen });
    });
  };
  look(0);
  while (waiting.length && all.length < most) {
    let best = 0;
    for (let i = 1; i < waiting.length; i++) if (waiting[i]!.area > waiting[best]!.area) best = i;
    const [{ from, mirror, window }] = waiting.splice(best, 1) as [typeof waiting[number]];
    const { normal: n, distance } = mirrors[mirror]!, r = all[from]!, back = (v: Vector) => add(v, scale(n, -2 * dot(v, n)));
    r.inner.push(all.length);
    all.push({
      seat: { position: add(back(r.seat.position), scale(n, 2 * distance)), right: back(r.seat.right), up: back(r.seat.up), forward: back(r.seat.forward) },
      cut: [...n, -distance - 1e-4], window, mirror, depth: r.depth + 1, inner: [], small: [],
    });
    look(all.length - 1);
  }
  return all;
}

/** The part of a window that a mirror covers, whatever may stand before it. */
function extent({ seat, cut, window }: Region, spread: readonly [number, number], silver: Float32Array, { first, count }: Mirror): { window: Window; area: number } | null {
  let [x0, y0, x1, y1] = [9, 9, -9, -9], area = 0;
  for (let t = first; t < first + count; t += 3) {
    let shape: [number, number, number][] = [];
    const over: number[] = [];
    for (let k = t; k < t + 3; k++) {
      const p: Vector = [silver[k * cornerSize]!, silver[k * cornerSize + 1]!, silver[k * cornerSize + 2]!], v = add(p, scale(seat.position, -1));
      shape.push([dot(v, seat.right) / spread[0], dot(v, seat.up) / spread[1], dot(v, seat.forward)]);
      over.push(cut[0] * p[0] + cut[1] * p[1] + cut[2] * p[2] + cut[3]);
    }
    if (over.every((o) => o <= 0)) continue;
    if (over.some((o) => o < 0)) shape = clip(shape, (_, i) => over[i]!);
    for (const side of [(p: Vector) => p[2] - near, (p: Vector) => p[0] - window[0] * p[2], (p: Vector) => window[2] * p[2] - p[0], (p: Vector) => p[1] - window[1] * p[2], (p: Vector) => window[3] * p[2] - p[1]])
      if (shape.length) shape = clip(shape, side);
    if (shape.length < 3) continue;
    let twice = 0;
    shape.forEach((p, i) => {
      const q = shape[(i + 1) % shape.length]!, x = p[0] / p[2], y = p[1] / p[2];
      twice += x * q[1] / q[2] - q[0] / q[2] * y;
      x0 = Math.min(x0, x); x1 = Math.max(x1, x); y0 = Math.min(y0, y); y1 = Math.max(y1, y);
    });
    area += Math.abs(twice) / 2;
  }
  return area > 0 ? { window: [x0, y0, x1, y1], area } : null;
}
function clip(shape: readonly [number, number, number][], side: (p: Vector, i: number) => number): [number, number, number][] {
  const out: [number, number, number][] = [], far = shape.map(side);
  shape.forEach((p, i) => {
    const j = (i + 1) % shape.length, q = shape[j]!, a = far[i]!, b = far[j]!;
    if (a >= 0) out.push(p);
    if (a >= 0 !== b >= 0) { const k = a / (a - b); out.push([p[0] + (q[0] - p[0]) * k, p[1] + (q[1] - p[1]) * k, p[2] + (q[2] - p[2]) * k]); }
  });
  return out;
}
