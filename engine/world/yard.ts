import type { Vec3 } from "../math/vector";

/** Твёрдое тело в мире: брусок (половины сторон) или шар, номер вещества, где середина, как летит и какой температуры, К. */
export interface Thing { kind: number; at: Vec3; half?: Vec3; radius?: number; speed?: Vec3; warmth?: number }
/** До какого размера дробить тело у места удара и вдали от него, м; закрыт ли верх комнаты. */
export interface Fineness { fine: number; rough: number; roof?: boolean }
/** Сыпучее, которое лежит кучей: номер вещества, столбы, насыпанные с начала (углы в мире), и шаг, с каким помним высоту, м. */
export interface Pile { kind: number; blocks: { low: Vec3; high: Vec3 }[]; finest: number }
/** Сыпучее льётся: номер источника (у каждого своя струя), откуда, радиус, м, скорость, м/с, и сколько секунд. */
export interface Sown { source: number; at: Vec3; radius: number; speed: number; seconds: number }
/** Твёрдые тела сцены: что стоит с начала, из чего они бывают (номера веществ) и как подробно их дробить. */
export interface Yard { things: Thing[]; made: number[]; grain: Fineness; pile?: Pile; /** Стеклянные полки, углы в мире, м. */ blocks?: { low: Vec3; high: Vec3 }[] }
