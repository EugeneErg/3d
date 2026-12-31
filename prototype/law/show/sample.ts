/** Один образец на испытании: кривая, числа для таблицы и правила, когда опыт кончен. */
import type { Point } from "./chart.ts";
import type { Test, Trial } from "./trials.ts";

/** Что образец спрашивает у ядра; k – его номер там. */
export interface Machine { press(k: number, dt: number, limit: number): number; parted(k: number): number; torn(k: number): number; split(k: number): number; travels(k: number): number; shows(k: number): number; extra(k: number): number }

const handful = 1;  // кругов поиска между взглядами на часы

export class Sample {
  readonly line: Point[] = [[0, 0]];
  peak = 0; until = 0; extra = 0; torn = false; fallen = false; over = false;
  private dropped = false;
  constructor(private readonly core: Machine, readonly k: number, readonly test: Test, readonly trial: Trial) {}

  get parted(): boolean { return !!this.core.parted(this.k); }
  /** Опыт кончился тем, что образец не выдержал. */
  get broken(): boolean { return this.fallen || (this.parted && !!this.core.split(this.k)); }
  /** Числа таблицы больше не изменятся. */
  get settled(): boolean { return this.over || this.fallen; }

  /** Кадр опыта: dt секунд показа, на счёт – не больше share мс. */
  live(dt: number, share: number): void {
    const { core, k, test, trial } = this, from = performance.now();
    if (this.over && !core.parted(k)) return;  // остановлен целым
    let busy = 1;
    while ((busy = core.press(k, dt, handful)) && performance.now() - from < share);
    if (this.over) return;
    const x = core.travels(k) * test.across, y = core.shows(k) * test.up, broken = this.parted, was = this.torn;
    this.torn = !!core.torn(k);
    if (!test.loads) { this.line.push([x, y]); this.peak = Math.max(this.peak, y); this.until = x; this.extra = core.extra(k); this.over = broken; return; }
    if (!busy && !broken && !this.fallen) { this.line.push([x, y]); if (!(test.first && was)) this.peak = Math.max(this.peak, y); this.extra = core.extra(k); }  // пока рвётся, всё звенит: сила скачет
    if (!(this.fallen ||= this.torn && y < this.peak * (test.spared ?? 0.1))) this.until = x;  // у растяжения – десятая доля, как у ASTM E8
    this.over = broken || (!!trial.first && this.torn) || (!!trial.end && x >= trial.end);
    if (this.dropped) return;
    if (this.fallen) { this.dropped = true; this.line.push([this.until, 0]); }  // опыт кончился; дальше тянется последний лоскут, сила в нём звенит
    else if (broken) { this.dropped = true; if (this.broken) this.line.push([x, 0]); }
  }
}
