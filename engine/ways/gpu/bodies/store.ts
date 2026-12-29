import { numbersIn } from "../../../math/shared";
import type { Substance } from "../../../matter/substances";
import { easeOf, type Solid } from "../../../body/solid";
import type { Thing } from "../../../world/yard";
import crowd from "./crowd.wgsl";
import sizes from "./sizes.wgsl";

const of = numbersIn(sizes);
/** Размеры записей и полок, чисел. Что они значат – в sizes.wgsl. */
export const RECORD = of("RECORD"), SHAPE = of("SHAPE"), LINKS = of("LINKS"), EACH = of("EACH"), PAIR = of("PAIR"), TOUCH = of("TOUCH"), HEAD = of("HEAD"), JOLT = of("JOLT"), FATE = of("FATE"), KINDS = of("KINDS");
/** Где в записи тела обращённая масса и живо ли оно, с какого места в ней номера, а не дробные числа (body/body.wgsl); где в начале crowd – сколько пар бывало больше всего. */
export const LIGHT = 3, ALIVE = 31, NAMES = 24, MOST = 9;
/** С какого места среди чисел тела в crowd лежит, чем его ускоряет то, что вокруг. */
export const DRIVES = numbersIn(crowd)("DRIVES");
/** Сколько из полки нужно форме. */
export const sizesOf = ({ corners, planes, rings, edges }: Solid) => ({ shape: corners.length + planes.length, links: rings.length * 2 + rings.reduce((n, r) => n + r.length, 0) + edges.length * 2 });

/** Раскладывает тело по полкам видеокарты. shape и links – с какого места в них свободно. */
export function pack({ solid, kind, at, turn = [0, 0, 0, 1], speed = [0, 0, 0], spin = [0, 0, 0], fixed = false }: Thing, { packs, grips }: Substance, shape: number, links: number): { record: ArrayBuffer; shape: Float32Array<ArrayBuffer>; links: Uint32Array<ArrayBuffer> } {
  const { corners, planes, rings, edges, round, reach, volume } = solid, record = new ArrayBuffer(RECORD * 4), f = new Float32Array(record), u = new Uint32Array(record);
  const ease = fixed ? [0, 0, 0, 0, 0, 0] : easeOf(solid).map(v => v / packs);
  f.set([...at, fixed ? 0 : 1 / (packs * volume), ...turn, ...speed, round, ...spin, reach, ease[0]!, ease[1]!, ease[2]!, Math.sqrt(grips), ease[3]!, ease[4]!, ease[5]!, kind]);
  const loops = links + rings.length * 2, list: number[] = [], heads: number[] = [];
  for (const r of rings) { heads.push(loops + list.length, r.length); list.push(...r); }
  u.set([shape, corners.length, shape + corners.length, planes.length, loops + list.length, edges.length, links, 1], 24);
  return { record, shape: new Float32Array([...corners.flatMap(c => [...c, 0]), ...planes.flatMap(p => [...p.out, p.far])]), links: new Uint32Array([...heads, ...list, ...edges.flat()]) };
}
