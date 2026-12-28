import { metallic, opaque, shinesOf } from "../matter/looks";
import type { Substance } from "../matter/substances";
import type { Box } from "../world/scene";
import type { Sight } from "./model";

/** Как выглядит всё, из чего сцена, числами для eye.wgsl. */
export interface Tones {
  /** Как налитое гасит свет, металл ли оно, его цвет и преломление. */
  poured: number[];
  /** Преломление застывшего и его мутность. */
  firm: number; hazes: number;
  /** По номеру вещества: цвет и 0 – прозрачное, 1 – непрозрачное, 2 и больше – металл, сверх двух – какая доля отражения зеркальная. */
  kinds: number[];
  /** Есть ли среди подвижного непрозрачное. */
  dark: boolean;
}

export function tonesOf({ kinds, pours, lumps }: Sight): Tones {
  const of = (f: (m: Substance) => number) => kinds.reduce((s, m, k) => s + pours[k]! * f(m), 0), rgb = (f: (m: Substance) => readonly number[]) => [0, 1, 2].map(c => of(m => f(m)[c]!));
  const metal = kinds.some((m, k) => pours[k]! > 0 && metallic(m)), bends = of(m => m.bends);
  return {
    poured: [...rgb(m => m.absorbs), metal ? 1 : 0, ...rgb(m => m.tint), bends], hazes: of(m => m.hazes),
    // Преломление твёрдого следует из плотности: молекулы те же, стоят реже или теснее (Гладстон и Дейл, 1863).
    firm: 1 + (bends - 1) * of(m => m.packs / m.density),
    kinds: Array.from({ length: 8 }, (_, k) => { const m = kinds[k]; return m ? [...m.tint, metallic(m) ? 2 + shinesOf(m) : opaque(m) ? 1 : 0] : [0, 0, 0, 0]; }).flat(),
    dark: metal || lumps.some(k => opaque(kinds[k]!)),
  };
}

/** Бруски стенок для world.wgsl: сначала непрозрачные, потом стёкла. */
export function barsOf(boxes: Box[]): { data: Float32Array<ArrayBuffer>; solids: number; all: number } {
  const solid = boxes.filter(b => "tint" in b.look), clear = boxes.filter(b => !("tint" in b.look));
  const row = ({ min, max, look }: Box) => "tint" in look ? [...min, 1, ...max, look.shines, ...look.tint, 0, 0, 0, 0, 0] : [...min, look.bends, ...max, 0, 0, 0, 0, 0, ...look.absorbs, 0];
  return { data: new Float32Array([...solid, ...clear].flatMap(row)), solids: solid.length, all: boxes.length };
}
