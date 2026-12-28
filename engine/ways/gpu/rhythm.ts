import type { World } from "../../world/world";
import type { Tally } from "./census";
import { stepsOf } from "./units";

/** Кадр по частям: на сколько шагов он делится, течёт ли что-нибудь, за сколько секунд считать обмен теплом и на каждом ли шаге. */
export interface Beat { steps: number; flows: boolean; lapse: number; each: boolean; /** Все тела стоят: везти их некуда. */ asleep: boolean }

/** Реже этого обмен не считаем: раз в столько кадров. */
const LULL = 8;
/** На сколько клеток за шаг может уехать кусок. Касание ищут не дальше клетки по обе стороны грани (clash.wgsl): уедет дальше – двое встречных проскочат друг друга. */
const HOP = 1;
/** На какую долю клетки тело вправе провалиться под своим весом, пока опора не ответила: крупнее – стопка дрожит. */
const SINK = 0.02;
/** Мир уснул, если столько переписей подряд никто не двигался быстрее стольких м/с. Считаем ответы, а не кадры: пока ответа нет, спать рано. */
const DOZE = 10, STILL = 0.001;

/** Решает, что и как часто считать. Ответ от этого не меняется: пропускаем только то, чего в мире сейчас нет. */
export class Rhythm {
  readonly full: number;
  private readonly rare: number;
  /** Обмен: сколько секунд не считан и сколько кадров ждал. */
  private due = 0; private idle = 0;
  /** Сколько ответов подряд всё стоит, и на каком кадре спрошен последний из них. */
  private calm = 0; private heard = 0;

  constructor(private readonly world: World) {
    this.full = stepsOf(world);
    // Тепло не должно за раз проходить больше восьмой части пути до равновесия с соседней клеткой (см. touches.wgsl): быстрые вещества считаем чаще.
    const spreads = Math.max(...world.kinds.map(m => m.conductsSolid / (m.packs * m.heatSolid)));
    this.rare = Math.max(1, Math.min(LULL, Math.floor(60 * world.size ** 2 / (8 * spreads * world.hurry))));
  }

  /** Кто-то вмешался: толкнул, повёл, добавил вещества. */
  wake(): void { this.calm = 0; }

  /** tally – последняя перепись; warm – есть ли в мире тёплое и холодное. */
  next(part: number, tally: Tally, warm: boolean): Beat {
    const span = part / 60, flows = tally.flowing > 0; this.due += span; this.idle++;
    // Пока ответ шёл, всё могло разогнаться, но не быстрее, чем падая.
    const { gravity, size, pulls } = this.world, pull = Math.hypot(...gravity), fast = tally.fastest + pull * (tally.age + 1) / 60;
    const steps = Math.max(1, flows ? Math.ceil(this.full * part - 1e-6) : pulls.length ? Math.ceil(this.full * part) : Math.ceil(span * Math.max(fast / (HOP * size), Math.sqrt(pull / (SINK * size))))), each = flows && warm;
    const lapse = each ? span / steps : this.idle % (flows ? LULL : this.rare) === 0 ? this.due : 0; if (lapse) this.due = 0;
    if (flows || tally.fastest > STILL) this.calm = 0; else if (tally.asked > this.heard) this.calm++;
    this.heard = tally.asked;
    return { steps, flows, lapse, each, asleep: this.calm > DOZE };
  }
}
