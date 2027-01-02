import { metallic, opaque, roughOf } from "../matter/looks";
import type { Grain, Substance } from "../matter/substances";
import type { Box } from "../world/scene";
import type { Sight } from "./model";

/** Как выглядит всё, из чего сцена, числами для eye.wgsl. */
export interface Tones {
  /** Как налитое гасит свет, металл ли оно, его цвет и преломление. */
  poured: number[];
  /** По номеру вещества, когда оно твёрдое: сколько красного, зелёного и синего гасит метр и как преломляет; и отдельно – сколько рассеивает. */
  clears: number[]; hazes: number[];
  /** По номеру вещества: цвет и 0 – прозрачное, 1 – непрозрачное, 2 и больше – металл, сверх двух – насколько он шершав. */
  kinds: number[];
  /** Рисунок каждого вещества, по номеру; ноль – одноцветное. */
  drawn: number[];
  /** Есть ли среди подвижного непрозрачное. */
  dark: boolean;
}

/** Все рисунки сцены, без повторов: и у тел, и у стенок. */
export const grainsOf = ({ kinds, boxes }: Sight): Grain[] => [...new Set([...kinds.map(m => m.grain), ...boxes.map(b => "tint" in b.look ? b.look.grain : undefined)])].filter(g => g !== undefined);
const nth = (all: Grain[], g?: Grain) => g ? all.indexOf(g) + 1 : 0;
/** Они же числами для eye.wgsl. */
export const grainRows = (all: Grain[]): number[] => Array.from({ length: 8 }, (_, k) => { const g = all[k]; return [...(g ? [...g.size, g.varies] : [1, 1, 1, 0]), ...Array.from({ length: 4 }, (_, n) => { const p = g?.parts[n]; return p ? [...p.tint, p.share] : [0, 0, 0, 0]; }).flat()]; }).flat();

export function tonesOf({ kinds, pours, yard }: Sight, grains: Grain[]): Tones {
  const of = (f: (m: Substance) => number) => kinds.reduce((s, m, k) => s + pours[k]! * f(m), 0), rgb = (f: (m: Substance) => readonly number[]) => [0, 1, 2].map(c => of(m => f(m)[c]!));
  const metal = kinds.some((m, k) => pours[k]! > 0 && metallic(m)), each = (none: number[], f: (m: Substance) => number[]) => Array.from({ length: 8 }, (_, k) => kinds[k] ? f(kinds[k]!) : none).flat();
  return {
    poured: [...rgb(m => m.absorbs), metal ? 1 : 0, ...rgb(m => m.tint), of(m => m.bends)],
    // Преломление твёрдого следует из плотности: молекулы те же, стоят реже или теснее (Гладстон и Дейл, 1863).
    clears: each([0, 0, 0, 1], m => [...m.absorbs, 1 + (m.bends - 1) * m.packs / m.density]), hazes: each([0], m => [m.hazes]), drawn: each([0], m => [nth(grains, m.grain)]),
    kinds: each([0, 0, 0, 0], m => [...m.tint, metallic(m) ? 2 + roughOf(m) : opaque(m) ? 1 : 0]),
    dark: metal || kinds.some((m, k) => (pours[k]! > 0 || yard?.made.includes(k)) && opaque(m)) || !!yard?.pile,
  };
}

/** Бруски стенок для path.wgsl: сначала непрозрачные, потом стёкла, последним – брусок вокруг всех, с запасом в миллиметр. */
export function barsOf(boxes: Box[], grains: Grain[]): { data: Float32Array<ArrayBuffer>; solids: number; all: number } {
  const solid = boxes.filter(b => "tint" in b.look), clear = boxes.filter(b => !("tint" in b.look));
  const row = ({ min, max, look }: Box) => "tint" in look ? [...min, 1, ...max, look.rough, ...look.tint, 0, 0, 0, 0, nth(grains, look.grain)] : [...min, look.bends, ...max, 0, 0, 0, 0, 0, ...look.absorbs, 0];
  const edge = (of: (b: Box) => readonly number[], pick: (...n: number[]) => number, off: number) => [0, 1, 2].map(a => boxes.length ? pick(...boxes.map(b => of(b)[a]!)) + off : -off), all = [...edge(b => b.min, Math.min, -0.001), 0, ...edge(b => b.max, Math.max, 0.001), ...Array<number>(9).fill(0)];
  return { data: new Float32Array([...[...solid, ...clear].flatMap(row), ...all]), solids: solid.length, all: boxes.length };
}
