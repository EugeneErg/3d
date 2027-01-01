import { fallen } from "../laws/flow";
import type { Vec3 } from "../math/vector";
import type { Drops } from "./world";

export function dice(seed: number): () => number {
  return () => (seed = (seed * 1103515245 + 12345) & 0x7fffffff) / 0x7fffffff;
}


/** Частицы в прямоугольнике: по две на клетку вдоль каждой стороны, чуть сбитые с мест. */
export function block(min: Vec3, max: Vec3, size: number, speed: Vec3, random: () => number): Float32Array {
  const s = size / 2, n = max.map((m, a) => Math.floor((m - min[a]!) / s + 0.01));
  const out = new Float32Array(n[0]! * n[1]! * n[2]! * 6);
  let o = 0;
  for (let k = 0; k < n[2]!; k++) for (let j = 0; j < n[1]!; j++) for (let i = 0; i < n[0]!; i++) {
    [i, j, k].forEach((q, a) => { out[o + a] = min[a]! + (q + 0.25 + 0.5 * random()) * s; out[o + 3 + a] = speed[a]!; });
    o += 6;
  }
  return out;
}

/** Носик: радиус, м, с какой скоростью из него течёт, м/с, и вязкость на плотность того, что течёт, м²/с. */
export interface Spout { radius: number; speed: number; thick: number }
/**
 * Кран: круглая струя, туда, куда тянет. Каждая частица выходит в свой миг внутри кадра и уже успела упасть, растянуться и сузиться по закону струи (fallen): иначе струя рвалась бы на слои.
 * Место по кругу и миг – ровные последовательности (золотое сечение), чтобы струя была одинаковой по всей длине.
 */
export function tap(at: Vec3, { radius, speed, thick }: Spout, size: number): (frame: number, gravity: Vec3) => Pick<Drops, "drops" | "jet"> {
  const each = Math.PI * radius ** 2 * speed / 60 / (size / 2) ** 3;
  return (frame, gravity) => {
    const from = Math.floor(frame * each), n = Math.floor((frame + 1) * each) - from, drops = new Float32Array(n * 6), g = Math.hypot(...gravity);
    // Носик смотрит вниз по y. Тянет вбок или не тянет совсем – струя не отвесная, и закон для неё другой: частицы летят сами.
    const jet = g > 0 && -gravity[1] > 0.999 * g;
    for (let k = 0; k < n; k++) {
      const turn = (from + k) * 2.39996, r = radius * Math.sqrt((from + k) * 0.7549 % 1), since = (k + 0.5) / n / 60, x = [r * Math.cos(turn), 0, r * Math.sin(turn)], v = [0, -speed, 0];
      if (jet) { const f = fallen(speed, thick, g, since); drops.set([at[0] + x[0]! * f.narrow, at[1] - f.drop, at[2] + x[2]! * f.narrow, -x[0]! * f.narrow * f.shrinks, -f.speed, -x[2]! * f.narrow * f.shrinks], k * 6); continue; }
      drops.set([...x.map((q, a) => at[a]! + q + v[a]! * since + gravity[a]! * since * since / 2), ...v.map((q, a) => q + gravity[a]! * since)], k * 6);
    }
    return { drops, jet };
  };
}
