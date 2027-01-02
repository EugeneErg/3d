import type { Vec3 } from "../math/vector";
import type { Substance } from "../matter/substances";
import type { Look } from "../matter/looks";
import type { Drops, Puff, World } from "./world";
import type { Lab } from "./lab";
import type { Sown, Thing, Yard } from "./yard";

/** Картинка: бруски, из которых нарисованы стенки, высота пола комнаты и откуда смотреть. */
export interface Box { min: Vec3; max: Vec3; look: Look }
export interface View { boxes: Box[]; floor: number; look: Vec3; distance: number; turn: number; tilt: number }

/** Воздействие снаружи: бросить кусок, лить струю, поменять воздух в комнате (температура, К). Больше в мир вмешаться нечем. */
export type Tool = { title: string } & ({ kind: "throw"; stuff: Substance; radius: number; warmth: number; speed: number; /** Летит прямо от глаза, а не падает из-под верха. */ straight?: boolean } | { kind: "pour"; stuff: Substance; radius: number; warmth: number; speed: number } | { kind: "air"; warmth: number } | { kind: "breathe"; /** Что выдохнуть, кг/с, и с какой скоростью, м/с: вверх или туда, куда смотрят. */ stuff: Substance; rate: number; radius: number; warmth: number; speed: number; up?: boolean });
/** Для зрителя: как зовётся, что сказать, чем вмешаться и докуда достаёт рука (внутренность сосуда, м). */
export interface Play {
  name: string; hint: string; tools: Tool[]; reach: { low: Vec3; high: Vec3 };
  /** Что доливается в этом кадре само. Струя выходит под той тяжестью, какая сейчас, м/с². */
  pour(frame: number, gravity: Vec3): Drops | null;
  /** Что само падает в этом кадре. */
  falls?(frame: number): Thing | null;
  /** Что в этом кадре само идёт в воздух. */
  breathes?(): Puff[];
  /** Сколько сыпучего вылилось в этом кадре. */
  sows?(): Sown;
}

/** Сцена целиком. Каждый берёт из неё только своё: ядро – мир, художник – картинку, страница – остальное. */
export type Scene = World & View & Play & { /** Есть – здесь бывают твёрдые тела. Если к тому же есть место для частиц, они стоят в воде и греются. */ yard?: Yard; /** Есть – здесь испытывают образцы в машинах. */ lab?: Lab };
