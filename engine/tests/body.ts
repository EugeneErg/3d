// Форма тел против известных ответов. Видеокарта не нужна: npm run bodies
import { box, bulkOf, cut, type Convex } from "../body/convex";
import { ballOf, brickOf, easeOf, solidOf } from "../body/solid";
import { dice } from "../world/shapes";
import { unit } from "../math/camera";
import type { Vec3 } from "../math/vector";

let bad = 0;
const say = (name: string, value: number, want: number, off: number) => { const ok = Math.abs(value - want) <= off; if (!ok) bad++; console.log(`${ok ? "ok  " : "BAD "} ${name}: ${value} (надо ${want} ± ${off})`); };
const h: Vec3 = [0.108, 0.35, 0.09], brick = brickOf(h), v = 8 * h[0] * h[1] * h[2];
say("брусок: объём", brick.volume / v, 1, 1e-12); say("брусок: ∫yy", brick.spread[1]! / (v * h[1] ** 2 / 3), 1, 1e-12);
const e = easeOf(brick); say("брусок: момент вокруг y", 1 / e[1]! / (v * (h[0] ** 2 + h[2] ** 2) / 3), 1, 1e-12);
say("шар: момент", 1 / easeOf(ballOf(0.1))[0]! / (0.4 * ballOf(0.1).volume * 0.01), 1, 1e-12);
// Клин от бруска: половина объёма, середина на трети.
const half = cut(box([1, 1, 1]), { out: unit([1, 1, 0]), far: 0 })!, b = bulkOf(half);
say("клин: объём", b.volume, 4, 1e-12); say("клин: середина", b.middle[0], -1 / 3, 1e-12); say("клин: граней", half.planes.length, 5, 0); say("клин: углов", half.corners.length, 6, 0);
// Режем наугад: сумма частей – целое, а у каждой части углов, рёбер и граней столько, сколько велит Эйлер.
const next = dice(7); let parts: Convex[] = [box(h)];
for (let k = 0; k < 200; k++) {
  const sizes = parts.map(p => bulkOf(p).volume), i = sizes.indexOf(Math.max(...sizes)), m = bulkOf(parts[i]!).middle, out = unit([next() - 0.5, next() - 0.5, next() - 0.5]), far = out.reduce((s, n, a) => s + n * m[a]!, 0);
  parts.splice(i, 1, ...[cut(parts[i]!, { out, far }), cut(parts[i]!, { out: out.map(n => -n) as Vec3, far: -far })].filter(p => p !== null));
}
say("201 осколок: штук", parts.length, 201, 0);
say("201 осколок: объём", parts.reduce((s, p) => s + bulkOf(p).volume, 0) / v, 1, 1e-12);
const about = (p: Convex) => { const q = bulkOf(p); return q.spread[1]! + q.volume * q.middle[1]! ** 2; };
say("201 осколок: ∫yy", parts.reduce((s, p) => s + about(p), 0) / (v * h[1] ** 2 / 3), 1, 1e-12);
say("201 осколок: Эйлер не сошёлся у", parts.filter(p => p.corners.length - solidOf(p).solid.edges.length + p.planes.length !== 2).length, 0, 0);
say("201 осколок: угол снаружи своей же плоскости, м", Math.max(...parts.flatMap(p => p.corners.flatMap(c => p.planes.map(q => q.out[0] * c[0] + q.out[1] * c[1] + q.out[2] * c[2] - q.far)))), 0, 1e-9);
console.log("граней у осколка больше всего:", Math.max(...parts.map(p => p.planes.length)));
if (bad) throw new Error(`не сошлось: ${bad}`);
