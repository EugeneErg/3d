import { easeOf, type Solid } from "../../../body/solid";
import type { Thing } from "../../../world/yard";

/** Сколько чисел в записи тела, см. body/body.wgsl. */
export const RECORD = 32;
/** Сколько места на полках формы у каждого тела: углов и граней, номеров на обход и рёбра. То же в fate.wgsl. */
export const SHAPE = 32, LINKS = 160;
/** Сколько из него нужно форме. */
export const sizesOf = ({ corners, planes, rings, edges }: Solid) => ({ shape: corners.length + planes.length, links: rings.length * 2 + rings.reduce((n, r) => n + r.length, 0) + edges.length * 2 });

/** Раскладывает тело по полкам видеокарты. shape и links – с какого места в них свободно. */
export function pack({ solid, kind, density, grips, at, turn = [0, 0, 0, 1], speed = [0, 0, 0], spin = [0, 0, 0], fixed = false }: Thing, shape: number, links: number): { record: ArrayBuffer; shape: Float32Array<ArrayBuffer>; links: Uint32Array<ArrayBuffer> } {
  const { corners, planes, rings, edges, round, reach, volume } = solid, record = new ArrayBuffer(RECORD * 4), f = new Float32Array(record), u = new Uint32Array(record);
  const ease = fixed ? [0, 0, 0, 0, 0, 0] : easeOf(solid).map(v => v / density);
  f.set([...at, fixed ? 0 : 1 / (density * volume), ...turn, ...speed, round, ...spin, reach, ease[0]!, ease[1]!, ease[2]!, Math.sqrt(grips), ease[3]!, ease[4]!, ease[5]!, kind]);
  const loops = links + rings.length * 2, list: number[] = [], heads: number[] = [];
  for (const r of rings) { heads.push(loops + list.length, r.length); list.push(...r); }
  u.set([shape, corners.length, shape + corners.length, planes.length, loops + list.length, edges.length, links, 1], 24);
  return { record, shape: new Float32Array([...corners.flatMap(c => [...c, 0]), ...planes.flatMap(p => [...p.out, p.far])]), links: new Uint32Array([...heads, ...list, ...edges.flat()]) };
}
