import type { Solid } from "../body/solid";
import { brickOf } from "../body/solid";
import type { Vec3 } from "../math/vector";
import type { Box } from "./scene";
import { GROUND, PLATFORM } from "./vessel";

/** Твёрдое тело в мире: форма, номер вещества, где стоит и как движется. fixed – стоит намертво. */
export interface Thing { solid: Solid; kind: number; at: Vec3; turn?: [number, number, number, number]; speed?: Vec3; spin?: Vec3; fixed?: boolean }
/** Мир из одних твёрдых тел: что в нём стоит с начала, сколько тел всего можно поставить и на сколько осколков завести место. Воды и тепла такие сцены пока не знают (docs/core-bodies.md, шаги 3 и 4). */
export interface Yard { things: Thing[]; seats: number; shards: number; /** Мельче куба с такой стороной, м, осколков не отделяем: насколько подробно крошим. */ crumb: number }

/** Стенки и пол – те же тела, только неподвижные. */
export function fence(boxes: Box[], kind: number): Thing[] {
  const still = (min: Vec3, max: Vec3): Thing => ({ solid: brickOf(min.map((v, a) => (max[a]! - v) / 2) as Vec3), kind, at: min.map((v, a) => (max[a]! + v) / 2) as Vec3, fixed: true });
  const [x, , z] = [0, 1, 2].map(a => (Math.min(...boxes.map(b => b.min[a]!)) + Math.max(...boxes.map(b => b.max[a]!))) / 2) as Vec3;
  return [...boxes.map(b => still(b.min, b.max)), still([x - PLATFORM, GROUND - THICK, z - PLATFORM], [x + PLATFORM, GROUND, z + PLATFORM])];
}
/** Толщина площадки, м: лишь бы не пробить. */
const THICK = 1;
