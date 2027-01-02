import type { Vec3 } from "../math/vector";
import { EARTH } from "./usual";
import type { World } from "./world";
import type { Yard } from "./yard";

/** Тяжесть для любой сцены: ровная или от тел. Тело стоит в долях размера сцены (x) и собирает свою долю жидкости (share);
 * сила такая, чтобы на поверхности собранного шара тянуло как на Земле, – в баке и в кастрюле одинаково. */
const PULLS = {
  "Земля": { even: EARTH, bodies: [] }, "Луна": { even: 1.62, bodies: [] }, "Невесомость": { even: 0, bodies: [] },
  "Вбок": { even: EARTH, way: [1, 0, 0], bodies: [] }, "Наискосок": { even: EARTH, way: [Math.SQRT1_2, -Math.SQRT1_2, 0], bodies: [] }, "Вверх": { even: EARTH, way: [0, 1, 0], bodies: [] },
  "К центру": { even: 0, bodies: [{ x: 0.5, share: 1 }] },
  "Две точки": { even: 0, bodies: [{ x: 0.25, share: 0.5 }, { x: 0.75, share: 0.5 }] },
} satisfies Record<string, { even: number; way?: Vec3; bodies: { x: number; share: number }[] }>;
export type Weight = keyof typeof PULLS;
export const WEIGHTS = Object.keys(PULLS) as Weight[];

/** Ставит сцене такую тяжесть. capped – верх сосуда выбирает зритель; иначе без ровной тяжести закрываем его сеткой: вода улетела бы за край мира. */
export function weigh(world: World & { yard?: Yard }, name: Weight, capped: boolean): void {
  const { even, way = [0, -1, 0], bodies } = PULLS[name] as (typeof PULLS)[Weight] & { way?: Vec3 }, at = (k: number, part: number) => world.cells[k]! * world.size * part;
  world.gravity = way.map(w => w * even) as Vec3; if (!capped) world.mesh = world.gravity[1] >= 0;
  // Сколько здесь того, что соберётся: налитое или насыпанное. Насыпать и надуть могут и потом, поэтому не меньше сороковой доли комнаты.
  const loose = world.yard?.pile?.blocks.reduce((s, { low, high }) => s + low.reduce((v, l, a) => v * (high[a]! - l), 1), 0), room = world.cells.reduce((v, c) => v * c * world.size, 1);
  const volume = world.yard?.pile || world.airy ? Math.max(loose ?? 0, room / 40) : world.capacity / world.rest * world.size ** 3, radius = (share: number) => Math.cbrt(3 * volume * share / (4 * Math.PI));
  world.pulls = bodies.map(b => ({ at: [at(0, b.x), at(1, 0.5), at(2, 0.5)] as Vec3, strength: EARTH * radius(b.share) ** 2, radius: radius(b.share) }));
}
