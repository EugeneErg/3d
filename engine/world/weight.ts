import type { Vec3 } from "../math/vector";
import { EARTH } from "./usual";
import type { World } from "./world";

/** Тяжесть для любой сцены: ровная или от тел. Тело стоит в долях размера сцены (x) и собирает свою долю жидкости (share);
 * сила такая, чтобы на поверхности собранного шара тянуло как на Земле, – в баке и в кастрюле одинаково. */
const PULLS = {
  "Земля": { even: EARTH, bodies: [] }, "Луна": { even: 1.62, bodies: [] }, "Невесомость": { even: 0, bodies: [] },
  "К центру": { even: 0, bodies: [{ x: 0.5, share: 1 }] },
  "Две точки": { even: 0, bodies: [{ x: 0.25, share: 0.5 }, { x: 0.75, share: 0.5 }] },
} satisfies Record<string, { even: number; bodies: { x: number; share: number }[] }>;
export type Weight = keyof typeof PULLS;
export const WEIGHTS = Object.keys(PULLS) as Weight[];

/** Ставит сцене такую тяжесть. capped – верх сосуда выбирает зритель; иначе без ровной тяжести закрываем его сеткой: вода улетела бы за край мира. */
export function weigh(world: World, name: Weight, capped: boolean): void {
  const { even, bodies } = PULLS[name], at = (k: number, part: number) => world.cells[k]! * world.size * part;
  world.gravity = [0, -even, 0]; if (!capped) world.mesh = even === 0;
  const volume = world.capacity / world.rest * world.size ** 3, radius = (share: number) => Math.cbrt(3 * volume * share / (4 * Math.PI));
  world.pulls = bodies.map(b => ({ at: [at(0, b.x), at(1, 0.5), at(2, 0.5)] as Vec3, strength: EARTH * radius(b.share) ** 2, radius: radius(b.share) }));
}
