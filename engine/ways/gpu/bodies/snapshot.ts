import { read } from "../../../device/read";
import type { Shelves } from "./shelves";
import { ALIVE, HEAD, LIGHT, NAMES, RECORD } from "./store";

/** Какие знаки дробного числа оставить: пять верных цифр. Младшие не нужны, а сжиматься мешают. */
const ROUGH = 0xffffff80;

/** Весь мир одной записью: впереди начало crowd, дальше все занятые места подряд – номер, тело, форма, обходы. */
export async function taken(shelves: Shelves): Promise<Uint8Array<ArrayBuffer>> {
  const { gpu, crowd, kept, slots } = shelves, [head, ...raw] = await Promise.all([read(gpu, crowd, HEAD * 4), ...kept.map(([b]) => read(gpu, b))]);
  const parts = [new Uint8Array(head!)], live = new Uint32Array(raw[0]!), form = new Uint32Array(raw[1]!);
  // Номера в записи тела не трогаем: это не дробные числа.
  for (let i = 0; i < live.length; i++) if (i % RECORD < NAMES) live[i]! &= ROUGH;
  for (let i = 0; i < form.length; i++) form[i]! &= ROUGH;
  for (let k = 0; k < slots; k++) if (live[k * RECORD + ALIVE]) parts.push(new Uint8Array(new Uint32Array([k]).buffer), ...kept.map(([, wide], n) => new Uint8Array(raw[n]!, k * wide, wide)));
  const all = new Uint8Array(parts.reduce((n, p) => n + p.length, 0)); let at = 0;
  for (const p of parts) { all.set(p, at); at += p.length; }
  return all;
}

/** Ставит записанный мир обратно на полки. Возвращает, сколько тел поставила страница и сколько из них не закреплено. */
export function restored({ gpu: { queue }, body, crowd, kept }: Shelves, state: Uint8Array): { count: number; moving: number } {
  const raw = state.slice().buffer, one = 4 + kept.reduce((n, [, wide]) => n + wide, 0), count = new Uint32Array(raw, 0, HEAD)[2]!; let moving = 0;
  queue.writeBuffer(crowd, 0, raw, 0, HEAD * 4); queue.writeBuffer(body, 0, new Uint8Array(body.size));
  for (let at = HEAD * 4; at < raw.byteLength; at += one) {
    const k = new Uint32Array(raw, at, 1)[0]!; let from = at + 4;
    if (k < count && new Float32Array(raw, from, RECORD)[LIGHT]) moving++;
    for (const [b, wide] of kept) { queue.writeBuffer(b, k * wide, raw, from, wide); from += wide; }
  }
  return { count, moving };
}
