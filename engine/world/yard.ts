import type { Vec3 } from "../math/vector";

/** Твёрдое тело в мире: брусок (половины сторон) или шар, номер вещества, где середина и как летит. */
export interface Thing { kind: number; at: Vec3; half?: Vec3; radius?: number; speed?: Vec3 }
/** До какого размера дробить тело у места удара и вдали от него, м; закрыт ли верх комнаты. */
export interface Fineness { fine: number; rough: number; roof?: boolean }
/** Твёрдые тела сцены: что стоит с начала, из чего они бывают (номера веществ) и как подробно их дробить. Тепла они пока не знают (docs/core-ice.md, шаг 2). */
export interface Yard { things: Thing[]; made: number[]; grain: Fineness }
