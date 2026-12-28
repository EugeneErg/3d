import type { Vec3 } from "../math/vector";
import type { Substance } from "./substances";

/** Как выглядит стенка: какую долю света отражает, какая часть отражения зеркальная. У прозрачной вместо этого – как преломляет и гасит. */
export type Look = { tint: Vec3; shines: number } | { bends: number; absorbs: Vec3 };

/** Металл гасит свет за миллионную долю метра, просто непрозрачное – за миллиметр. */
export const metallic = (m: Substance) => m.absorbs[0] > 1e6, opaque = (m: Substance) => m.absorbs[0] > 1e3;
/** Какая доля отражения зеркальная, если металл шершавый. На глаз: должна следовать из шероховатости. */
const ROUGH = 0.35;
export const shinesOf = (m: Substance) => metallic(m) ? ROUGH : 0;
/** Какую долю теплового света вещество излучает: сколько не отразило, столько и отдаёт (Кирхгоф). Цвет считаем одинаковым и для тепла. */
export const emitsOf = (m: Substance) => 1 - (m.tint[0] + m.tint[1] + m.tint[2]) / 3;
/** Вид стенки из этого вещества. */
export const lookOf = (m: Substance): Look => opaque(m) ? { tint: m.tint, shines: shinesOf(m) } : { bends: m.bends, absorbs: m.absorbs };

/** Крашеная стенка лабиринта и торец стекла: они тоньше клетки, физике не видны и веществом не заданы. */
export const PAINT: Look = { tint: [0.80, 0.42, 0.20], shines: 0 }, EDGE: Look = { tint: [0.24, 0.44, 0.40], shines: 0.1 };
