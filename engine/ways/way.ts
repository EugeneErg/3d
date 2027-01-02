import type { Grains, Things } from "./sight";
import type { Vec3 } from "../math/vector";
import type { Sown, Thing } from "../world/yard";
import type { Drops, Grip, Hand, Puff } from "../world/world";
import type { Audit } from "./gpu/auditor";

/** Всё ли в порядке с жителями мира: сколько твёрдых на месте, сколько улетело за край, у скольких место – уже не число. */
export interface Health { firm: number; gone: number; bad: number; /** Скольким соседям не хватило места: их касаний мир не видел. */ lost: number }

export interface Crowd { objects: number; particles: number }

/** Подпись у тела: над какой точкой, кто это и что с ним. */
export interface Note { at: Vec3; title: string; text: string }

/** Способ вести мир. Кто пользуется, не знает, частицы внутри или тела. */
export interface Way {
  readonly count: number;
  /** Которое по счёту состояние мира и которое расположение вещества, см. sight. */
  readonly edition: number; readonly layout: number;
  /** Больше не поместится. */
  readonly full: boolean;
  /** Сколько сейчас того, что едет целиком, и частиц вещества. Осколки и куски льда знает только видеокарта, поэтому ответ не сразу. */
  crowd(): Promise<Crowd>;
  /** Что показать художнику. */
  readonly sight: { grains?: Grains; things?: Things };
  /** Что умеет только мир, где есть чему течь. */
  readonly flows?: Flows;
  /** Что подписать у тел; нет – нечего. */
  readonly notes?: Note[];
  /** Поставить или бросить тело. */
  put(thing: Thing): void;
  /** Лить сыпучее на кучу; нет – куч здесь не бывает. reaches – сколько метров от eye вдоль way до кучи или пола; мимо – ноль. */
  sow?(sown: Sown): void; reaches?(eye: Vec3, way: Vec3): number;
  health(): Promise<Health>;
  /** Состояние одной записью, чтобы переслать; пусто – слишком велико, его повторяют по записи действий. load ставит обратно в такую же сцену. */
  save(): Promise<Uint8Array<ArrayBuffer> | null>; load(state: Uint8Array): void;
  /** Ждёт ответа видеокарты: до него следующий кадр не начать. Нет – не ждёт. */
  readonly waits?: Promise<void> | null;
  /** Записывает кусок мира длиной в part шестидесятых секунды, не больше одной. В одной отправке – один кадр. */
  frame(encoder: GPUCommandEncoder, part?: number): void;
  free(): void;
}
/** Долить, поменять воздух, толкнуть рукой, вести держателем, свести книгу. */
export interface Flows {
  add(more: Drops): void; /** Источник в воздухе на один кадр. */ breathe(puff: Puff): void; air(warmth: number): void; audit(): Promise<Audit>;
  hand: Hand | null; readonly hold: Grip | null; readonly warm: boolean;
}
