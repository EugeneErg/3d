import type { Vec3 } from "../math/vector";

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

/**
 * Кран: круглая струя вниз. Каждая частица выходит в свой миг внутри кадра, поэтому, падая, струя вытягивается, а не рвётся на слои.
 * Место по кругу и миг – ровные последовательности (золотое сечение), чтобы струя была одинаковой по всей длине.
 */
export function tap(at: Vec3, radius: number, speed: number, size: number): (frame: number, gravity: Vec3) => Float32Array {
  const each = Math.PI * radius ** 2 * speed / 60 / (size / 2) ** 3;
  return (frame, gravity) => {
    const from = Math.floor(frame * each), n = Math.floor((frame + 1) * each) - from, out = new Float32Array(n * 6);
    for (let k = 0; k < n; k++) {
      const turn = (from + k) * 2.39996, r = radius * Math.sqrt((from + k) * 0.7549 % 1);
      // Вышла на since секунд раньше конца кадра и уже успела упасть: иначе весь кадр летел бы с одной скоростью и отрывался от соседних.
      const since = (k + 0.5) / n / 60, x = [r * Math.cos(turn), 0, r * Math.sin(turn)], v = [0, -speed, 0];
      out.set([...x.map((q, a) => at[a]! + q + v[a]! * since + gravity[a]! * since * since / 2), ...v.map((q, a) => q + gravity[a]! * since)], k * 6);
    }
    return out;
  };
}

/** Грани прямоугольного куска: у частиц верхнего слоя – ближайшая сторона. Двойка – единица плюс доля застывшего. */
export function sides(drops: Float32Array, min: Vec3, max: Vec3, size: number): Float32Array<ArrayBuffer> {
  const out = new Float32Array(drops.length / 6 * 4);
  for (let p = 0; p < drops.length / 6; p++) {
    const x = [0, 1, 2].map(a => drops[p * 6 + a]!), far = [...x.map((v, a) => v - min[a]!), ...x.map((v, a) => max[a]! - v)], k = far.indexOf(Math.min(...far));
    if (far[k]! < size / 2) { out[p * 4 + k % 3] = k < 3 ? -2 : 2; out[p * 4 + 3] = far[k]!; }
  }
  return out;
}

/** Рядами, а не как попало: так лежат частицы твёрдого. */
export const inRows = () => 0.5;

/** Брусок твёрдого: частицы рядами и грани по бокам. */
export function brick(min: Vec3, max: Vec3, size: number, speed: Vec3 = [0, 0, 0]): Solid {
  const drops = block(min, max, size, speed, inRows); return { drops, faces: sides(drops, min, max, size) };
}

/** Шар твёрдого: та же укладка от его середины во все стороны – иначе он тяжелее с одного бока, – но только то, что внутри. Грань у верхнего слоя смотрит от середины. */
export function ball(at: Vec3, radius: number, size: number, speed: Vec3 = [0, 0, 0]): Solid {
  const half = Math.ceil(2 * radius / size) * size / 2, all = block(at.map(v => v - half) as Vec3, at.map(v => v + half) as Vec3, size, speed, inRows), drops: number[] = [], faces: number[] = [];
  for (let p = 0; p < all.length; p += 6) {
    const to = [0, 1, 2].map(a => all[p + a]! - at[a]!), far = Math.hypot(...to); if (far > radius) continue;
    drops.push(...all.subarray(p, p + 6)); faces.push(...(radius - far < size / 2 && far > 0 ? [...to.map(v => ROUND * v / far), radius - far] : [0, 0, 0, 0]));
  }
  return { drops: new Float32Array(drops), faces: new Float32Array(faces) };
}
/** Твёрдое: частицы и грани. */
export interface Solid { drops: Float32Array; faces: Float32Array<ArrayBuffer> }
/** Длина грани у круглого: застыло целиком (единица) и сглаживается с соседними (тройка), см. ways/gpu/face. */
const ROUND = 4;

/** Номер частицы, ближайшей к точке. */
export function nearest(drops: Float32Array, to: Vec3): number {
  let best = 0, least = Infinity;
  for (let p = 0; p < drops.length / 6; p++) { const d = Math.hypot(...to.map((v, a) => v - drops[p * 6 + a]!)); if (d < least) { least = d; best = p; } }
  return best;
}

