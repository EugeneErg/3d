// Запись расчёта: tests/film.cpp пишет, здесь читаем. О картинке не знает.
const GRAIN = 1 / 4000; // м в единице записи
export class Film {
  readonly points: number; readonly skins: number; readonly frames: number; readonly when: Float32Array; readonly piece: Uint16Array; readonly skin: Uint16Array; private readonly balls: Int16Array; private readonly track: Int16Array;
  constructor(b: ArrayBuffer) {
    const [points, skins, frames] = new Uint32Array(b, 0, 3) as unknown as [number, number, number]; this.points = points; this.skins = skins; this.frames = frames; let o = 12; const take = <T>(make: (at: number) => T, bytes: number): T => { const t = make(o); o += bytes; return t; };
    this.when = take(at => new Float32Array(b, at, frames), 4 * frames); this.piece = take(at => new Uint16Array(b, at, skins), 2 * skins); this.skin = take(at => new Uint16Array(b, at, 3 * skins), 6 * skins); this.balls = take(at => new Int16Array(b, at, 3 * frames), 6 * frames); this.track = take(at => new Int16Array(b, at, 3 * points * frames), 0);
  }
  get length(): number { return this.when[this.frames - 1]!; }
  /** Где точки и шар в миг t: между кадрами – по прямой. */
  at(t: number, points: Float32Array, ball: Float32Array): void {
    let k = 0; while (k < this.frames - 2 && this.when[k + 1]! <= t) k++; const a = this.when[k]!, s = Math.max(0, Math.min(1, (t - a) / (this.when[k + 1]! - a))), n = 3 * this.points, i = k * n, mix = (from: Int16Array, p: number, q: number) => (from[p]! + (from[q]! - from[p]!) * s) * GRAIN;
    for (let c = 0; c < n; c++) points[c] = mix(this.track, i + c, i + n + c); for (let c = 0; c < 3; c++) ball[c] = mix(this.balls, 3 * k + c, 3 * k + 3 + c);
  }
}
