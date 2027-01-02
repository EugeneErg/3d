import type { Substance } from "../matter/substances";

/** Тяжесть на Земле, м/с². */
export const EARTH = 9.81;
/** Комнатная температура, К. */
export const ROOM = 293;
/** Частиц в полной клетке: по две вдоль каждой стороны. */
export const PER_CELL = 8;
/** Воздух комнаты: из каждого вещества его доля, какая в нём обычно бывает. */
export const airOf = (kinds: Substance[]) => { const all = kinds.reduce((s, m) => s + (m.aired ?? 0), 0); return kinds.map(m => (m.aired ?? 0) / all); };
/** Обычная комната: атмосфера, 20 °C, кухонная пыль, ничего не держат и никто не притягивает. */
export const usual = () => ({ mesh: false, airy: false, gap: false, hurry: 1, stove: 0, outside: 1, outsideWarmth: ROOM, pulls: [], wind: [0, 0, 0] as [number, number, number], dust: 5e10, rest: PER_CELL, sweeps: 40, puts: [], grip: null, hint: "", tools: [], reach: { low: [0, 0, 0] as [number, number, number], high: [0, 0, 0] as [number, number, number] } });
