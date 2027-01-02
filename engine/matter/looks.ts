import type { Vec3 } from "../math/vector";
import type { Grain, Substance } from "./substances";

/** Как выглядит стенка: какую долю света отражает, насколько шершава, если это металл (0 – не металл), из каких она зёрен. У прозрачной вместо этого – как преломляет и гасит. */
export type Look = { tint: Vec3; rough: number; grain?: Grain } | { bends: number; absorbs: Vec3 };

/** Металл гасит свет за миллионную долю метра, просто непрозрачное – за миллиметр. */
export const metallic = (m: Substance) => m.absorbs[0] > 1e6, opaque = (m: Substance) => m.absorbs[0] > 1e3;
/** Шероховатость металла (альфа из GGX): 0 – зеркало, 1 – матовый. Прокат без полировки, по памяти. */
const ROLLED = 0.3;
export const roughOf = (m: Substance) => metallic(m) ? ROLLED : 0;
/** Какую долю теплового света вещество излучает: сколько не отразило, столько и отдаёт (Кирхгоф). Цвет считаем одинаковым и для тепла. */
export const emitsOf = (m: Substance) => 1 - (m.tint[0] + m.tint[1] + m.tint[2]) / 3;
/** Вид стенки из этого вещества. */
export const lookOf = (m: Substance): Look => opaque(m) ? { tint: m.tint, rough: roughOf(m), grain: m.grain } : { bends: m.bends, absorbs: m.absorbs };

/** Крашеная стенка лабиринта и торец стекла: они тоньше клетки, физике не видны и веществом не заданы. */
export const PAINT: Look = { tint: [0.80, 0.42, 0.20], rough: 0 }, EDGE: Look = { tint: [0.24, 0.44, 0.40], rough: 0 };
/** Белый кафель: отражает восемь десятых. */
export const TILE: Look = { tint: [0.82, 0.82, 0.8], rough: 0 };
