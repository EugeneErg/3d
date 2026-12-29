import { cross, dot, sub, unit } from "../math/camera";
import type { Vec3 } from "../math/vector";

/** Плоскость: наружу смотрит out, тело там, где out·x ≤ far. */
export interface Plane { out: Vec3; far: number }
/** Выпуклый многогранник. Плоскости – его суть; углы и обход граней из них следуют и лежат рядом, чтобы не искать заново. */
export interface Convex { planes: Plane[]; corners: Vec3[]; /** На каждую плоскость – углы её грани по кругу, против часовой, если смотреть снаружи. */ rings: number[][] }

const mix = (a: Vec3, b: Vec3, t: number): Vec3 => [a[0] + (b[0] - a[0]) * t, a[1] + (b[1] - a[1]) * t, a[2] + (b[2] - a[2]) * t];

/** Брусок с серединой в нуле. */
export function box(half: Vec3): Convex {
  const corners = Array.from({ length: 8 }, (_, i): Vec3 => [i & 1 ? half[0] : -half[0], i & 2 ? half[1] : -half[1], i & 4 ? half[2] : -half[2]]);
  const planes = [0, 1, 2].flatMap(a => [-1, 1].map((s): Plane => ({ out: [0, 1, 2].map(k => k === a ? s : 0) as Vec3, far: half[a]! })));
  return { planes, corners, rings: [[0, 4, 6, 2], [1, 3, 7, 5], [0, 1, 5, 4], [2, 6, 7, 3], [0, 2, 3, 1], [4, 5, 7, 6]] };
}

/** Что остаётся от тела по внутреннюю сторону плоскости; ничего – null. Обратная плоскость даёт вторую половину. */
export function cut({ planes, corners, rings }: Convex, by: Plane): Convex | null {
  const deep = corners.map(c => dot(by.out, c) - by.far), wide = Math.max(...corners.map(c => Math.hypot(...c)), 1e-9), slack = 1e-9 * wide;
  if (deep.every(d => d >= -slack)) return null;
  if (deep.every(d => d <= slack)) return { planes, corners, rings };
  const kept: Vec3[] = [], place = new Map<string, number>(), next = new Map<number, number>();
  const put = (key: string, at: () => Vec3) => { let i = place.get(key); if (i === undefined) { i = kept.push(at()) - 1; place.set(key, i); } return i; };
  const left: { plane: Plane; ring: number[] }[] = [];
  rings.forEach((ring, f) => {
    const out: number[] = []; let leaves = -1, enters = -1;
    ring.forEach((a, k) => {
      const b = ring[(k + 1) % ring.length]!, x = deep[a]!, y = deep[b]!;
      if (x <= slack) out.push(put(`${a}`, () => corners[a]!));
      // Угол, лежащий на самой плоскости, – уже точка разреза, новой не нужно.
      if (x < -slack && y > slack || x > slack && y < -slack) { const [i, j] = a < b ? [a, b] : [b, a], at = put(`${i}-${j}`, () => mix(corners[i]!, corners[j]!, deep[i]! / (deep[i]! - deep[j]!))); out.push(at); if (y > 0) leaves = at; else enters = at; }
      else if (Math.abs(x) <= slack) { if (y > slack) leaves = out[out.length - 1]!; const c = deep[ring[(k + ring.length - 1) % ring.length]!]!; if (c > slack) enters = out[out.length - 1]!; }
    });
    if (out.length > 2) left.push({ plane: planes[f]!, ring: out });
    // Новая грань обходит разрез навстречу остальным.
    if (leaves >= 0 && enters >= 0 && leaves !== enters) next.set(enters, leaves);
  });
  const ring: number[] = []; for (let at = next.keys().next().value!; ring.length < next.size && !ring.includes(at); at = next.get(at)!) { ring.push(at); if (!next.has(at)) break; }
  if (ring.length > 2) left.push({ plane: by, ring });
  return { planes: left.map(l => l.plane), corners: kept, rings: left.map(l => l.ring) };
}

/** Объём, середина и как объём разложен вокруг неё: ∫xx, ∫yy, ∫zz, ∫xy, ∫xz, ∫yz. Точно, по граням: тело складывается из пирамид с вершиной в одном угле (Mirtich, 1996, по памяти). */
export interface Bulk { volume: number; middle: Vec3; spread: number[] }
const PAIRS = [[0, 0], [1, 1], [2, 2], [0, 1], [0, 2], [1, 2]] as const;
export function bulkOf({ corners, rings }: Convex): Bulk {
  const top = corners[0]!, spread = new Array<number>(6).fill(0); let volume = 0; const sum: Vec3 = [0, 0, 0];
  for (const ring of rings) for (let k = 1; k + 1 < ring.length; k++) {
    const [a, b, c] = [ring[0]!, ring[k]!, ring[k + 1]!].map(i => sub(corners[i]!, top)) as [Vec3, Vec3, Vec3], v = dot(a, cross(b, c)) / 6, s = [0, 1, 2].map(q => a[q]! + b[q]! + c[q]!);
    volume += v; for (let q = 0; q < 3; q++) sum[q]! += v * s[q]! / 4;
    PAIRS.forEach(([i, j], n) => { spread[n]! += v / 20 * (s[i]! * s[j]! + a[i]! * a[j]! + b[i]! * b[j]! + c[i]! * c[j]!); });
  }
  const off = sum.map(v => v / volume) as Vec3;
  return { volume, middle: off.map((v, a) => v + top[a]!) as Vec3, spread: PAIRS.map(([i, j], n) => spread[n]! - volume * off[i]! * off[j]!) };
}

/** Рёбра: каждое один раз. */
export const edgesOf = ({ rings }: Convex): [number, number][] => rings.flatMap(r => r.map((a, k): [number, number] => [a, r[(k + 1) % r.length]!])).filter(([a, b]) => a < b);
/** Плоскость через точку. */
export const planeAt = (out: Vec3, at: Vec3): Plane => { const n = unit(out); return { out: n, far: dot(n, at) }; };
