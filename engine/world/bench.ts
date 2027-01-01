import { AIR, GRANITE, STEEL, WATER } from "../matter/substances";
import { asked, MIDDLE, stuffs, tests } from "./lab";
import { cook } from "./recipe";
import type { Scene } from "./scene";
import { airOf } from "./usual";

/** Нарезка следующего образца: каждый новый чуть другой, как в лаборатории. */
let dice = 77123;
/** Образцы в машинах: опыт way, вещество kind или все сразу. Вокруг пустая комната, сосуда нет. */
export function bench(way: number, kind: number | null): Scene {
  const test = tests[way]!, kinds = asked(way, kind), many = kinds.length > 1, scene = cook({
    name: "Испытания", vessel: [2 * MIDDLE, 0.6, 2 * MIDDLE], cell: 0.05, around: 0, above: 0,
    view: { turn: test.wide ? 0.35 : !test.lies ? (many ? 0.25 : 0.5) : many ? -1.25 : -1.15, tilt: test.together && many ? 0.42 : many ? 0.2 : 0.12, distance: 0.6 },
  }), { low } = scene.reach, used = [WATER, AIR, ...new Set([...stuffs, GRANITE, STEEL])], all = (v: number) => used.map(() => v);
  return { ...scene, kinds: used, pours: used.map((_, k) => k ? 0 : 1), thick: all(0), air: airOf(used), boxes: [], floor: low[1], look: [low[0] + MIDDLE, low[1] + 0.1, low[2] + MIDDLE], yard: { things: [], made: used.slice(2).map((_, k) => k + 2), grain: { fine: 1, rough: 1 } }, lab: { way, kinds, dice: dice += 7919 } };
}
