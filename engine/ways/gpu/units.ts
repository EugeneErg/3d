import { gasHeat } from "../../matter/heat";
import { densityOf, type World } from "../../world/world";

/** В чём ядро считает целые числа: килограммы и джоули книги и сверки. */
export interface Units { density: number; joule: number; sumKg: number; sumJoule: number; whole: number }

const poured = (world: World) => world.kinds.filter((_, k) => world.pours[k]! > 0);

export function unitsOf(world: World): Units {
  const density = densityOf(world), whole = density * world.size ** 3, full = Math.max(...poured(world).map(m => gasHeat(m, m.boils))) + 2e5, all = whole / world.rest * world.capacity;
  return { density, whole, joule: whole * full / 2 ** 27, sumKg: all / 2 ** 30, sumJoule: all * full / 2 ** 30 };
}

/** На сколько шагов делить кадр. Частица не должна проскакивать больше двух с половиной клеток за шаг, а сам шаг –
 * быть длиннее половины того, за что капиллярная волна проходит клетку (Brackbill и др., 1992): иначе натяжение раскачивает поверхность. */
export function stepsOf(world: World): number {
  const { size, kinds, pours } = world, ripple = Math.sqrt(densityOf(world) * size ** 3 / (4 * Math.PI * kinds.reduce((s, m, k) => s + pours[k]! * m.tension, 0)));
  return Math.ceil(Math.max(world.topSpeed / 60 / (2.5 * size), 1 / 60 / (0.5 * ripple)));
}

/** Может ли налитое само застыть: есть ли здесь что-нибудь холоднее его точки плавления. */
export function setsAlone(world: World): boolean {
  const coldest = world.outside > 0 ? Math.min(world.warmth, world.outsideWarmth, ...world.heats.filter((_, i) => world.solid[i] === 1)) : 0;
  return poured(world).some(m => m.melts > coldest);
}
/** Заметно ли теплее или холоднее комнаты. */
export const differs = (world: World, warmth: number) => world.outside > 0 && Math.abs(warmth - world.outsideWarmth) > 1;
