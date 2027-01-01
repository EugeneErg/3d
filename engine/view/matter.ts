import type { Shelf } from "./easel";
import type { Model } from "../ways/sight";
import type { Sight } from "./model";

/** Из чего сложен мир – для луча. Художник ведёт луч и не знает, сетки это или тела: спрашивает through из code. */
export interface Matter<M extends Model = Model> {
  /** Программа с through и faceAt. */
  readonly code: string;
  /** Постоянные для каждого вида программы и какой вид нужен сейчас. */
  readonly variants: Record<string, number>[]; readonly variant: number;
  /** Бывает ли здесь туман. */
  readonly foggy: boolean;
  /** Есть ли здесь разные жидкости: тогда луч спрашивает, что он проходит. */
  readonly brews: boolean;
  show(scene: Sight, model: M): void;
  /** Перед кадром: что-то могло появиться впервые. */
  ready(): void;
  /** Что нужно и глазу, и свету; и что сверх того – только глазу. */
  shelf(): Shelf; own(): Shelf;
  update(work: GPUComputePassEncoder): void;
}
