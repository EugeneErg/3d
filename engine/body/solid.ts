import type { Vec3 } from "../math/vector";
import { box, bulkOf, edgesOf, type Bulk, type Convex, type Plane } from "./convex";

/** Форма твёрдого тела. Начало – в его середине масс. Кто с ней работает, не знает, брусок это, осколок или шар. */
export interface Solid extends Bulk {
  /** Углы, грани, рёбра; у шара – один угол. */
  corners: Vec3[]; planes: Plane[]; rings: number[][]; edges: [number, number][];
  /** На сколько тело выступает за них во все стороны, м. */
  round: number;
  /** Как далеко от середины его самая дальняя точка, м. */
  reach: number;
}

/** Многогранник как тело: середина масс переезжает в начало. Возвращает и то, где она была. */
export function solidOf(shape: Convex): { solid: Solid; middle: Vec3 } {
  const { volume, middle, spread } = bulkOf(shape), corners = shape.corners.map(c => c.map((v, a) => v - middle[a]!) as Vec3);
  const planes = shape.planes.map(({ out, far }) => ({ out, far: far - out.reduce((s, n, a) => s + n * middle[a]!, 0) }));
  return { middle, solid: { volume, middle: [0, 0, 0], spread, corners, planes, rings: shape.rings, edges: edgesOf(shape), round: 0, reach: Math.max(...corners.map(c => Math.hypot(...c))) } };
}
export const brickOf = (half: Vec3): Solid => solidOf(box(half)).solid;
/** Шар: точка с радиусом. */
export function ballOf(radius: number): Solid {
  const volume = 4 / 3 * Math.PI * radius ** 3, own = volume * radius ** 2 / 5;
  return { volume, middle: [0, 0, 0], spread: [own, own, own, 0, 0, 0], corners: [[0, 0, 0]], planes: [], rings: [], edges: [], round: radius, reach: radius };
}

/** Насколько тело легко раскрутить: обращённый момент инерции на единицу плотности. Порядок тот же, что у spread. */
export function easeOf({ spread }: Bulk): number[] {
  const [xx, yy, zz, xy, xz, yz] = spread as [number, number, number, number, number, number], a = yy + zz, b = xx + zz, c = xx + yy, d = -xy, e = -xz, f = -yz;
  const A = b * c - f * f, D = e * f - d * c, E = d * f - e * b, det = a * A + d * D + e * E;
  return [A, a * c - e * e, a * b - d * d, D, E, d * e - a * f].map(v => v / det);
}
