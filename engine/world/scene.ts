import type { Vec3 } from "../math/vector";
import type { Substance } from "../matter/substances";
import type { Drops, World } from "./world";

/** Картинка: чем нарисованы стенки и откуда смотреть. */
export interface Box { min: Vec3; max: Vec3; kind: "wall" | "edge" | "floor" | "glass" | "metal" }
export interface View { boxes: Box[]; look: Vec3; distance: number; turn: number; tilt: number }

/** Воздействие снаружи: бросить кусок, лить струю, поменять воздух в комнате (температура, К). Больше в мир вмешаться нечем. */
export type Tool = { title: string } & ({ kind: "throw"; stuff: Substance; radius: number; warmth: number; speed: number } | { kind: "pour"; stuff: Substance; radius: number; warmth: number; speed: number } | { kind: "air"; warmth: number });
/** Для зрителя: как зовётся, что сказать, чем вмешаться и докуда достаёт рука (внутренность сосуда, м). */
export interface Play {
  name: string; hint: string; tools: Tool[]; reach: { low: Vec3; high: Vec3 };
  /** Что доливается в этом кадре само. Струя выходит под той тяжестью, какая сейчас, м/с². */
  pour(frame: number, gravity: Vec3): Drops | null;
}

/** Сцена целиком. Каждый берёт из неё только своё: ядро – мир, художник – картинку, страница – остальное. */
export type Scene = World & View & Play;
