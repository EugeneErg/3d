import type { World } from "../../world/world";
import { Calm, fastestNow, type Tally } from "./census";
import { stepsOf } from "./units";

/** Кадр по частям: на сколько шагов он делится, течёт ли что-нибудь, за сколько секунд считать обмен теплом и на каждом ли шаге. */
export interface Beat { steps: number; flows: boolean; lapse: number; each: boolean; /** Все тела стоят: везти их некуда. */ asleep: boolean }

/** Реже этого обмен не считаем: раз в столько кадров. */
const LULL = 8;
/** На сколько клеток за шаг может уехать кусок. Касание ищут не дальше клетки по обе стороны грани (clash.wgsl): уедет дальше – двое встречных проскочат друг друга. */
const HOP = 1;
/** На какую долю клетки тело вправе провалиться под своим весом, пока опора не ответила: крупнее – стопка дрожит. */
const SINK = 0.02;
/** Медленнее стольких м/с – стоит. */
const STILL = 0.001;

/** Решает, что и как часто считать. Ответ от этого не меняется: пропускаем только то, чего в мире сейчас нет. */
export class Rhythm {
  readonly full: number;
  private readonly rare: number;
  /** Обмен: сколько секунд не считан и сколько кадров ждал. */
  private due = 0; private idle = 0;
  private readonly calm = new Calm(STILL);

  constructor(private readonly world: World) {
    this.full = stepsOf(world);
    // Тепло не должно за раз проходить больше восьмой части пути до равновесия с соседней клеткой (см. touches.wgsl): быстрые вещества считаем чаще.
    const spreads = Math.max(...world.kinds.map(m => m.conductsSolid / (m.packs * m.heatSolid)));
    this.rare = Math.max(1, Math.min(LULL, Math.floor(60 * world.size ** 2 / (8 * spreads * world.hurry))));
  }

  /** Кто-то вмешался: толкнул, повёл, добавил вещества. */
  wake(): void { this.calm.wake(); }

  /** Всё время, за которое обмен ещё не считали. */
  private spend(): number { const { due } = this; this.due = 0; return due; }
  /** tally – последняя перепись; warm – есть ли в мире тёплое и холодное. */
  next(part: number, tally: Tally, warm: boolean): Beat {
    const span = part / 60, flows = tally.flowing > 0; this.due += span; this.idle++;
    // В воздухе всегда что-то летит: его считаем каждый кадр.
    if (this.world.airy && !flows) return { steps: 1, flows, lapse: this.spend(), each: true, asleep: true };
    const { gravity, size, pulls } = this.world, pull = Math.hypot(...gravity), fast = fastestNow(tally, pull);
    const steps = Math.max(1, flows ? Math.ceil(this.full * part - 1e-6) : pulls.length ? Math.ceil(this.full * part) : Math.ceil(span * Math.max(fast / (HOP * size), Math.sqrt(pull / (SINK * size))))), each = flows && warm;
    const lapse = each ? span / steps : this.idle % (flows ? LULL : this.rare) === 0 ? this.due : 0; if (lapse) this.due = 0;
    return { steps, flows, lapse, each, asleep: this.calm.asleep(tally, flows) };
  }
}
