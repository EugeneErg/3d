import { arrives, FLOOR, SKY } from "../laws/light";
import { along, cross, dot, sub, unit } from "../math/camera";
import type { Vec3 } from "../math/vector";
import type { Light } from "../matter/lights";
import type { View } from "../world/scene";
import type { Sight } from "./model";

/** Чем светим и где он стоит, если это не небо. */
export interface Lamp { light: Light; at: Vec3 | null }

/** Где повесить фонарь, если его ещё не двигали. */
export const hang = (l: Light, scene: Pick<View, "look" | "distance">): Vec3 | null => l.shy ? along(scene.look, unit(l.way), l.away * scene.distance) : null;

/** Плитка пола, м: у большой сцены крупнее, чтобы не рябила. */
const TILE = 0.05, BIG = 0.25, FAR = 1.5;
/** Запас карты света по краям: наклонный луч задевает сцену чуть дальше её углов. */
const SPARE = 1.12;
/** Синус высоты солнца, ниже которого не считаем: у горизонта путь света в воздухе делился бы на ноль. */
const LOWEST = 0.05;
/** Источник внутри самой сцены: карта света не становится бесконечной. */
const CLOSEST = 0.2;

/** Источник глазами сцены, числами для eye.wgsl: куда до него, как он велик, какой кусок мира накрывает карта света; burn – во сколько раз светится раскалённое. */
export function shone({ light: l, at }: Lamp, scene: Sight, rays: number, dark: boolean): { shines: number[]; burn: Vec3 } {
  const block = scene.cells.map(c => c * scene.size) as Vec3, middle = block.map(v => v / 2) as Vec3;
  const from = at ? sub(at, middle) : l.way, away = at ? Math.hypot(...from) : l.away, to = unit(from), near = 1 / away;
  const side = unit(cross(to, Math.abs(to[1]) > 0.9 ? [1, 0, 0] : [0, 1, 0])), over = cross(side, to), { glow, above, dome, walls, burn } = arrives(l, away, Math.max(to[1], LOWEST));
  let wide = 0;
  for (let k = 0; k < 8; k++) {
    const q = block.map((v, a) => (k >> a) & 1 ? v / 2 : -v / 2) as Vec3, r = Math.max(1 - dot(q, to) * near, CLOSEST);
    wide = Math.max(wide, Math.abs(dot(q, side)) / r, Math.abs(dot(q, over)) / r);
  }
  return { burn, shines: [...to, near, ...middle, l.radius / away, ...glow, wide * SPARE, ...side, scene.distance > FAR ? BIG : TILE, ...over, rays, ...above, FLOOR, ...dome, dark ? 1 : 0, ...SKY, scene.floor, ...walls] };
}
