import type { Stage } from "./stage";

/** Точек в картинке: сначала столько; не успевает – меньше. На физику это не влияет. */
const PIXELS = [1.4e6, 1.05e6, 0.8e6, 0.6e6, 0.45e6];
/** Кадр дольше, мс, – не успевает. На каждой чёткости смотрим столько мс. Чёткости хуже друг друга меньше чем на такую долю – всё равно что равны. */
const LATE = 19, LOOK = 1500, ALIKE = 1.07;

/** Подробность картинки под силу устройства: не успевает – берёт грубее, пока не успеет. Экран показывает кадр только в свой миг, поэтому 18 мс работы и 30 выглядят одинаково:
 * одна ступень может ничего не изменить, хотя следующая изменит. Прошли все и не успели – берём самую чёткую из тех, что не медленнее лучшей. */
export class Detail {
  /** Сколько длится кадр, мс, сглажено. */
  beat = 0;
  private level = 0; private judged = 0; private seen: number[] = []; private settled = false; private kept: number | null = null; private was = performance.now();
  constructor(private readonly stage: Stage) {
    stage.changed.push(() => { this.judged = 0; this.seen = []; this.settled = false; });
    addEventListener("resize", () => this.resize()); this.resize();
  }
  /** Держит чёткость по счёту level, пока не отпустят (null): замеру нужна всегда одна и та же. Возвращает, сколько точек вышло. */
  hold(level: "finest" | "coarsest" | null): number {
    if (level) { this.kept ??= this.level; this.level = level === "finest" ? 0 : PIXELS.length - 1; } else if (this.kept !== null) { this.level = this.kept; this.kept = null; }
    this.resize(); return this.stage.canvas.width * this.stage.canvas.height;
  }
  private resize(): void {
    const { canvas, camera } = this.stage, w = canvas.clientWidth, h = canvas.clientHeight, k = Math.min(devicePixelRatio || 1, Math.sqrt(PIXELS[this.level]! / (w * h)));
    canvas.width = Math.max(1, Math.round(w * k)); canvas.height = Math.max(1, Math.round(h * k));
    camera.aspect = w / h;
  }
  /** Кадр показан в миг t. */
  tick(t: number): void {
    this.beat += (Math.min(t - this.was, 500) - this.beat) * 0.1; this.was = t;
    if (this.kept !== null || this.settled || this.stage.pace > 1 || t - this.judged < LOOK) return;
    if (this.judged && this.beat > LATE) {
      this.seen[this.level] = this.beat;
      if (this.level < PIXELS.length - 1) this.level++; else { const best = Math.min(...this.seen.filter(Boolean)); this.level = this.seen.findIndex(ms => ms <= best * ALIKE); this.settled = true; }
      this.resize();
    }
    this.judged = t;
  }
}
