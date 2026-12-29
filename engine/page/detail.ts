import type { Stage } from "./stage";

/** Точек в картинке: сначала столько; не успевает – меньше. На физику это не влияет. */
const PIXELS = [1.4e6, 0.9e6, 0.6e6, 0.4e6];

/** Подробность картинки под силу устройства. Раз в две секунды: не успевает – берёт грубее; не помогло – значит, дело не в картинке, и возвращает как было. */
export class Detail {
  /** Сколько длится кадр, мс, сглажено. */
  beat = 0;
  private level = 0; private judged = 0; private before = 0; private settled = false; private kept: number | null = null; private was = performance.now();
  constructor(private readonly stage: Stage) {
    stage.changed.push(() => { this.judged = 0; this.before = 0; this.settled = false; });
    addEventListener("resize", () => this.resize()); this.resize();
  }
  /** Держит чёткость по счёту level, пока не отпустят (null): замеру нужна всегда одна и та же. Возвращает, сколько точек вышло. */
  hold(level: "finest" | "coarsest" | null): number {
    if (level) { this.kept ??= this.level; this.level = level === "finest" ? 0 : PIXELS.length - 1; } else if (this.kept !== null) { this.level = this.kept; this.kept = null; }
    this.resize(); return this.stage.canvas.width * this.stage.canvas.height;
  }
  private resize(): void {
    const { canvas, camera } = this.stage, w = innerWidth, h = innerHeight, k = Math.min(devicePixelRatio || 1, Math.sqrt(PIXELS[this.level]! / (w * h)));
    canvas.width = Math.max(1, Math.round(w * k)); canvas.height = Math.max(1, Math.round(h * k));
    camera.aspect = w / h;
  }
  /** Кадр показан в миг t. */
  tick(t: number): void {
    this.beat += (Math.min(t - this.was, 500) - this.beat) * 0.1; this.was = t;
    if (this.kept !== null || this.settled || this.stage.pace > 1 || t - this.judged < 2000) return;
    if (this.judged && this.before && this.beat > this.before * 0.93) { this.level--; this.settled = true; this.resize(); }
    else if (this.judged && this.beat > 19 && this.level < PIXELS.length - 1) { this.before = this.beat; this.level++; this.resize(); }
    else this.before = 0;
    this.judged = t;
  }
}
