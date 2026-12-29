// Брусок из тетраэдров: те же пять в кубике, что в ../main.cpp. Готовит всё, что видеокарта потом только читает.
export type V = [number, number, number];
const sub = (a: V, b: V): V => [a[0] - b[0], a[1] - b[1], a[2] - b[2]], cross = (a: V, b: V): V => [a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0]], dot = (a: V, b: V) => a[0] * b[0] + a[1] * b[1] + a[2] * b[2];
const CUBE = [[[0, 1, 2, 4], [3, 2, 1, 7], [5, 4, 7, 1], [6, 7, 4, 2], [1, 2, 4, 7]], [[1, 3, 0, 5], [2, 0, 3, 6], [4, 5, 6, 0], [7, 6, 5, 3], [0, 3, 5, 6]]], SIDES = [[1, 2, 3], [0, 3, 2], [0, 1, 3], [0, 2, 1]];
export interface Side { one: number; two: number; a: number[]; b: number[]; nodes: number[]; along: V; across: V; out: V; area: number }
export interface Mesh { rest: V[]; cells: number[][]; inverse: V[][]; volume: number[]; sides: Side[]; faces: number[][]; /** Углы узла: часть и какой по счёту. */ corners: [number, number][][]; /** Самый узкий размер части, м. */ thin: number }
export function brick(size: V, step: number, dice: () => number): Mesh {
  const n = size.map(l => Math.max(2, Math.round(l / step))), rest: V[] = [], cells: number[][] = [], at = (i: number, j: number, k: number) => (k * (n[1]! + 1) + j) * (n[0]! + 1) + i;
  for (let k = 0; k <= n[2]!; k++) for (let j = 0; j <= n[1]!; j++) for (let i = 0; i <= n[0]!; i++) { const p = [i, j, k].map((q, a) => size[a]! / n[a]! * (q + (q && q < n[a]! ? (dice() - 0.5) * 0.36 : 0))); rest.push([p[0]! - size[0] / 2, p[1]!, p[2]! - size[2] / 2]); }
  for (let k = 0; k < n[2]!; k++) for (let j = 0; j < n[1]!; j++) for (let i = 0; i < n[0]!; i++) for (const t of CUBE[(i + j + k) & 1]!) cells.push(t.map(b => at(i + (b & 1), j + (b >> 1 & 1), k + (b >> 2))));
  const inverse: V[][] = [], volume: number[] = []; let thin = Infinity;
  for (const c of cells) {
    let [a, b, d] = [1, 2, 3].map(k => sub(rest[c[k]!]!, rest[c[0]!]!)) as [V, V, V], v = dot(a, cross(b, d)); if (v < 0) { [c[2], c[3]] = [c[3]!, c[2]!]; [b, d] = [d, b]; v = -v; }
    const g = [cross(b, d), cross(d, a), cross(a, b)].map(r => r.map(q => q / v) as V); inverse.push(g); volume.push(v / 6); thin = Math.min(thin, ...g.map(r => 1 / Math.hypot(...r)));
  }
  const seen = new Map<string, [number, number]>(), sides: Side[] = [], faces = cells.map(() => [0, 0, 0, 0]), corners: [number, number][][] = rest.map(() => []);
  cells.forEach((c, e) => { c.forEach((p, k) => corners[p]!.push([e, k])); SIDES.forEach((s, k) => {
    const nodes = s.map(q => c[q]!), key = [...nodes].sort((a, b) => a - b).join(), was = seen.get(key); if (!was) { seen.set(key, [e, k]); return; }
    const [one, face] = was, a = SIDES[face]!, first = a.map(q => cells[one]![q]!), along = sub(rest[first[1]!]!, rest[first[0]!]!), across = sub(rest[first[2]!]!, rest[first[0]!]!), out = cross(along, across), l = Math.hypot(...out);
    sides.push({ one, two: e, a, b: first.map(q => c.indexOf(q)), nodes: first, along, across, out: out.map(q => q / l) as V, area: l / 2 }); faces[one]![face] = sides.length; faces[e]![k] = -sides.length;
  }); });
  return { rest, cells, inverse, volume, sides, faces, corners, thin };
}
