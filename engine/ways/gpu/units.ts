import { gasHeat } from "../../matter/heat";
import { spreadsOf } from "../../laws/flow";
import type { Substance } from "../../matter/substances";
import { densityOf, type World } from "../../world/world";

/** В чём ядро считает целые числа: килограммы и джоули книги и сверки. */
export interface Units { density: number; joule: number; sumKg: number; sumJoule: number; whole: number }

const poured = (world: World) => world.kinds.filter((_, k) => world.pours[k]! > 0);

/** Плотность, от которой считаем мерку в сцене из одного воздуха, кг/м³. Одно число книги вмещает 16 таких клеток, а крупинки могут набиться в клетку вплотную: берём с запасом вдвое. */
const light = ({ kinds }: World) => Math.max(...kinds.filter(m => m.floats).map(m => m.packs)) / 8;
export function unitsOf(world: World): Units {
  // Где ничего не налито, а только летает, мерка мельче: дыма в клетке микрограммы.
  const density = world.airy && world.start().length === 0 && world.kinds.some(m => m.floats) ? light(world) : densityOf(world), whole = density * world.size ** 3, full = Math.max(...poured(world).map(m => gasHeat(m, m.boils))) + 2e5, all = whole / world.rest * world.capacity;
  return { density, whole, joule: whole * full / 2 ** 27, sumKg: all * Math.max(...world.kinds.map(m => m.packs)) / density / 2 ** 30, sumJoule: all * full / 2 ** 30 };
}

/** На сколько шагов делить кадр. Частица не должна проскакивать больше двух с половиной клеток за шаг, а сам шаг –
 * быть длиннее половины того, за что капиллярная волна проходит клетку (Brackbill и др., 1992): иначе натяжение раскачивает поверхность. */
export function stepsOf(world: World): number {
  const { size, kinds, pours } = world, ripple = Math.sqrt(densityOf(world) * size ** 3 / (4 * Math.PI * kinds.reduce((s, m, k) => s + pours[k]! * m.tension, 0)));
  return Math.ceil(Math.max(world.topSpeed / 60 / (2.5 * size), 1 / 60 / (0.5 * ripple)));
}

/** Вихри мельче клетки – тоже вязкость, 0,17² клетки на сдвиг (stir), а за шаг скорость проходит не больше двух с половиной клеток, см. stepsOf. */
const SWIRLS = 0.17 ** 2 * 2.5;
/** До какой доли от начальной доводим ошибку трения. */
const MISS = 0.01;
/** Сколько обходов нужно трению слоёв, если вязкость самого густого на плотность – thick, м²/с, а шаг – dt. За шаг сдвиг расходится на √(thick · dt):
 * чем это больше в клетках, тем дольше искать (Young, 1954). Больше, чем давлению, не даём: недосчитанное трение слабее настоящего, но ничего не разгоняет. */
export function rubsOf(world: World, thick: number, dt: number): number {
  const tied = 8 * (thick * dt / world.size ** 2 + SWIRLS), share = tied / (1 + tied), haste = 2 / (1 + Math.sqrt(1 - share ** 2));
  return Math.min(world.sweeps, Math.ceil(Math.log(MISS) / Math.log(haste - 1)));
}
/** Вязкость на плотность у того, что наливают: made – какое вещество, не сказано – налитое. */
export const thickOf = (world: World, made: number | undefined, warmth: number) => Math.max(...(made === undefined ? poured(world) : [world.kinds[made]!]).map(m => spreadsOf(m, Math.max(warmth, m.melts))));

/** Может ли налитое само застыть: есть ли здесь что-нибудь холоднее его точки плавления. */
export function setsAlone(world: World): boolean {
  const coldest = world.outside > 0 ? Math.min(world.warmth, world.outsideWarmth, ...world.heats.filter((_, i) => world.solid[i] === 1)) : 0;
  return poured(world).some(m => m.melts > coldest);
}
/** Заметно ли теплее или холоднее комнаты. */
export const differs = (world: World, warmth: number) => world.outside > 0 && Math.abs(warmth - world.outsideWarmth) > 1;
