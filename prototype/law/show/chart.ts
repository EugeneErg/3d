/** График опыта: ход машины и то, что меряют. */
export type Point = readonly [number, number];
export type Range = readonly [number, number];
export interface Known { peak?: Range; until?: Range; curve?: readonly Point[] }  // измеренное: наибольшее напряжение, МПа; где разрушается, %; кривая
export const number = (x: number, digits: number): string => x.toFixed(digits).replace(".", ",");
const step = (span: number): number => { const p = 10 ** Math.floor(Math.log10(span / 4)); return [1, 2, 5, 10].map((k) => k * p).find((s) => span / s <= 5)!; };

/** Подписи осей: что по горизонтали и что по вертикали. */
export interface Axes { across: string; up: string }

export function plot(canvas: HTMLCanvasElement, known: Known, axes: Axes, line: readonly Point[]): void {
  const ratio = devicePixelRatio, w = canvas.clientWidth, h = canvas.clientHeight, g = canvas.getContext("2d")!;
  if (canvas.width !== Math.round(w * ratio) || canvas.height !== Math.round(h * ratio)) { canvas.width = Math.round(w * ratio); canvas.height = Math.round(h * ratio); }
  g.setTransform(ratio, 0, 0, ratio, 0, 0); g.clearRect(0, 0, w, h);
  const all = [...line, ...(known.curve ?? [])];
  const far = Math.max((known.until?.[1] ?? 0) * 1.15, ...all.map((p) => p[0] * 1.05)), high = Math.max((known.peak?.[1] ?? 0) * 1.2, ...all.map((p) => p[1] * 1.08)), left = 46, right = 10, top = 22, foot = 24;
  const x = (e: number): number => left + (e / far) * (w - left - right), y = (s: number): number => h - foot - (s / high) * (h - top - foot);
  g.font = "12px system-ui, sans-serif"; g.lineWidth = 1; g.strokeStyle = "rgba(22,37,44,.14)"; g.fillStyle = "#4a5c64";
  g.textAlign = "right"; g.textBaseline = "middle";
  for (let s = 0, d = step(high); s <= high; s += d) { g.beginPath(); g.moveTo(left, y(s)); g.lineTo(w - right, y(s)); g.stroke(); g.fillText(number(s, d < 0.1 ? 2 : d < 1 ? 1 : 0), left - 6, y(s)); }
  g.textAlign = "center"; g.textBaseline = "top";
  for (let e = 0, d = step(far); e <= far; e += d) g.fillText(number(e, d < 0.1 ? 2 : d < 1 ? 1 : 0), x(e), h - foot + 6);
  g.textAlign = "left"; g.fillText(axes.up, 6, 3); g.textAlign = "right"; g.fillText(axes.across, w - right, 3);
  const thick = 5;  // точки толщины у чисел без разброса
  g.fillStyle = "rgba(196,98,16,.22)";
  if (known.peak) { const y1 = y(known.peak[1]), y0 = y(known.peak[0]); g.fillRect(left, Math.min(y1, y0 - thick), w - left - right, Math.max(thick, y0 - y1)); }
  if (known.until) { const x0 = x(known.until[0]), x1 = x(known.until[1]); g.fillRect(Math.min(x0, x1 - thick), top, Math.max(thick, x1 - x0), h - top - foot); }
  g.lineWidth = 2.5; g.lineJoin = "round";
  const draw = (points: readonly Point[], colour: string): void => { g.strokeStyle = colour; g.beginPath(); points.forEach(([e, s], k) => (k ? g.lineTo(x(e), y(s)) : g.moveTo(x(e), y(s)))); g.stroke(); };
  if (known.curve) draw(known.curve, "#c46210");
  draw(line, "#0a5f98");
}
