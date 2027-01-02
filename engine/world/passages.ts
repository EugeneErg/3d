import { dice } from "./shapes";

/** Лист клеток: 1 – пусто, 0 – стенка. Первая строка – нижняя. */
export type Plan = Uint8Array[];
/** Прорезает в листе прямоугольник; концы не включая. */
export const dig = (plan: Plan, x0: number, x1: number, y0: number, y1: number): void => { for (let y = y0; y < y1; y++) plan[y]!.fill(1, x0, x1); };
/** Ходы лабиринта n × n на листе таких размеров, шаг pitch клеток, стенка в клетку. Из любого хода в любой ведёт ровно один путь. Роем от хода from. */
export function passages(wide: number, tall: number, n: number, pitch: number, seed: number, from: [number, number]): Plan {
  const plan = Array.from({ length: tall }, () => new Uint8Array(wide)), random = dice(seed), P = pitch;
  for (let b = 0; b < n; b++) for (let a = 0; a < n; a++) dig(plan, a * P + 1, a * P + P, b * P + 1, b * P + P);
  const seen = new Set([from[0] + from[1] * n]), way = [from];
  while (way.length) {
    const [a, b] = way.at(-1)!;
    const next = ([[1, 0], [-1, 0], [0, 1], [0, -1]] as const).map(([x, y]) => [a + x, b + y] as [number, number])
      .filter(([x, y]) => x >= 0 && y >= 0 && x < n && y < n && !seen.has(x + y * n));
    if (!next.length) { way.pop(); continue; }
    const [c, d] = next[Math.floor(random() * next.length)]!;
    seen.add(c + d * n); way.push([c, d]);
    if (a !== c) dig(plan, Math.max(a, c) * P, Math.max(a, c) * P + 1, b * P + 1, b * P + P);
    else dig(plan, a * P + 1, a * P + P, Math.max(b, d) * P, Math.max(b, d) * P + 1);
  }
  return plan;
}
/** Стенки листа брусками как можно крупнее: их меньше, а место то же. Концы не включая. */
export function bricks(plan: Plan): { low: [number, number]; high: [number, number] }[] {
  const done = plan.map(row => row.slice()), out: { low: [number, number]; high: [number, number] }[] = [], shut = (x: number, y: number) => x < done[0]!.length && y < done.length && !done[y]![x];
  for (let y = 0; y < done.length; y++) for (let x = 0; x < done[0]!.length; x++) {
    if (!shut(x, y)) continue;
    let wide = 1, tall = 1;
    while (shut(x + wide, y)) wide++;
    while (Array.from({ length: wide }, (_, k) => shut(x + k, y + tall)).every(Boolean)) tall++;
    dig(done, x, x + wide, y, y + tall); out.push({ low: [x, y], high: [x + wide, y + tall] });
  }
  return out;
}
