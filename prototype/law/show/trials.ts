// Рецепты опытов: вещество, скорость, размер блока и числа из справочников. Физики здесь нет.
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, iron, lead, rubber } from "../../../web/src/domain/stiff.ts";
import type { Known, Point, Range } from "./chart.ts";

export const names = ["Сталь", "Свинец", "Резина", "Гранит"], stuffs: readonly Stuff[] = [iron, lead, rubber, granite];
/** pace – м/с, как в лаборатории; fast – во сколько раз показ быстрее; digits – знаков у процентов; end – на скольких процентах кончить; first – кончить на первом надрыве: дальше счёт ещё не держит; real – чем названа рыжая колонка, если это не измерение. */
export interface Trial { pace: number; fast?: number; grain: number; digits: number; known: Known; neck?: Range; at?: number; end?: number; first?: boolean; real?: string; note: string }
export interface Test { title: string; change: string; until: string; trials: readonly Trial[] }

/** Сжатие без трения о плиты: истинное напряжение – из растяжения, площадь растёт, как велит объём. */
const squeezed = (truth: (flowed: number) => number): Point[] => [[0, 0], ...Array.from({ length: 41 }, (_, k) => { const e = 0.0015 + k * 0.01; return [e * 100, truth(-Math.log(1 - e)) / (1 - e)] as const; })];

export const tests: readonly Test[] = [
  { title: "Растяжение", change: "удлинение", until: "Удлинение до разрыва, %", trials: [
    { pace: 1.3e-4, fast: 125, grain: 0.007, digits: 0, known: { peak: [380, 475], until: [28, 40] }, neck: [57, 66], note: "Сталь 1020, горячий прокат. Утончается в шейку и рвётся, но немного позже, чем в жизни: блоки в шейке сдают по одному." },
    { pace: 1.3e-4, fast: 125, grain: 0.007, digits: 0, known: { peak: [12, 17], until: [31, 60] }, note: "Сила сошлась. Рвётся позже, чем в жизни: когда рваться шейке свинца, мы пока знаем плохо." },
    { pace: 0.08, grain: 0.01, digits: 0, known: { peak: [21, 28], until: [705, 771] }, first: true, note: "Рвётся позже измеренного. Разрыв до конца не досчитан: останавливаемся на первом надрыве." },
    { pace: 1.6e-5, grain: 0.007, digits: 3, known: { peak: [12.5, 12.5], until: [0.031, 0.031] }, note: "Растягивается на 0,04 мм, глазом не видно. Лопается сразу." },
  ] },
  { title: "Сжатие", change: "сжатие", until: "Сжатие до разрушения, %", trials: [
    { pace: 6e-5, fast: 133, grain: 0.008, digits: 0, known: { curve: squeezed((e) => 260 * (1 + 230 * e) ** 0.19) }, at: 30, end: 40, real: "по формуле", note: "Рыжая кривая – формула без трения о плиты, с теми же числами стали, что у нас. Это проверка счёта, не опыт. С трением должно быть немного выше." },
    { pace: 6e-5, fast: 133, grain: 0.008, digits: 0, known: { curve: squeezed((e) => 26.4 * e ** 0.28) }, at: 30, end: 40, real: "по формуле", note: "Рыжая кривая – измеренный чистый свинец без трения о плиты; по ней взято и наше упрочнение. С трением должно быть немного выше." },
    { pace: 0.008, grain: 0.01, digits: 0, known: { curve: Array.from({ length: 21 }, (_, k) => { const l = 1 - k * 0.02; return [k * 2, 0.27 * (1 / l ** 2 - l)] as const; }) }, at: 30, end: 40, real: "по формуле", note: "Рыжая кривая – формула без трения о плиты, с тем же числом резины, что у нас. Это проверка счёта, не опыт. С трением должно быть немного выше." },
    { pace: 2.5e-5, grain: 0.008, digits: 2, known: { peak: [183, 183], until: [0.45, 0.45] }, note: "Держит, потом разом ломается. 183 МПа и жёсткость закон знает заранее; как и когда он треснет – его ответ. Число кусков пока зависит от размера блока." },
  ] },
];
