// Рецепты опытов: вещество, скорость, размер блока и числа из справочников. Физики здесь нет.
import type { Stuff } from "../../../web/src/domain/stiff.ts";
import { granite, iron, lead, rubber } from "../../../web/src/domain/stiff.ts";
import type { Axes, Known, Point, Range } from "./chart.ts";

export const names = ["Сталь", "Свинец", "Резина", "Гранит"], stuffs: readonly Stuff[] = [iron, lead, rubber, granite];
/** pace – м/с, как в лаборатории; fast – во сколько раз показ быстрее (меньше единицы – медленнее); digits – знаков у чисел по горизонтали; end – на каком ходе кончить; first – кончить на первом надрыве: дальше счёт ещё не держит; real – чем названа рыжая колонка, если это не измерение. */
export interface Trial { pace: number; fast?: number; grain: number; digits: number; known: Known; extra?: Range; at?: number; end?: number; first?: boolean; real?: string; note: string }
/** across, up – во сколько раз умножить метры и паскали ядра, чтобы вышли единицы графика; spared – упала сила ниже этой доли наибольшей, значит разрушился; loads – нагружают до разрушения, как в лаборатории, а не бьют; first – наибольшее ищем только до первого надрыва; until и extra – строки таблицы, extra – с множителем; apart – м между образцами, когда показаны все. */
export interface Test { title: string; axes: Axes; across: number; up: number; loads: boolean; spared?: number; first?: boolean; peak: string; until?: string; extra?: readonly [string, number]; apart: number; trials: readonly Trial[] }

/** Сжатие между плитами: истинное напряжение – из растяжения, площадь растёт, как велит объём, трение о плиты добавляет μ·d/3h (Siebel, по памяти). Образец 3×3×6 см, трение 0,2. */
const pressed = (at: number, stress: number): number => stress * (1 + (0.2 * 0.03 / Math.sqrt(1 - at)) / (3 * 0.06 * (1 - at)));
const squeezed = (truth: (flowed: number) => number): Point[] => [[0, 0], ...Array.from({ length: 41 }, (_, k) => { const e = 0.0015 + k * 0.01; return [e * 100, pressed(e, truth(-Math.log(1 - e)) / (1 - e))] as const; })];

export const tests: readonly Test[] = [
  { title: "Растяжение", axes: { across: "удлинение, %", up: "МПа" }, across: 100, up: 1e-6, loads: true, peak: "Наибольшее напряжение, МПа", until: "Удлинение до разрыва, %", extra: ["Сужение в шейке, %", 100], apart: 0.09, trials: [
    { pace: 1.3e-4, fast: 125, grain: 0.007, digits: 0, known: { peak: [380, 475], until: [28, 40] }, extra: [57, 66], note: "Сталь 1020, горячий прокат. Утончается в шейку и рвётся, чуть позже, чем в жизни." },
    { pace: 1.3e-4, fast: 125, grain: 0.007, digits: 0, known: { peak: [12, 17], until: [31, 60] }, note: "Сила сошлась. Вытянуться в остриё свинцу положено, но рвётся он намного позже, чем в жизни." },
    { pace: 0.08, grain: 0.01, digits: 0, known: { peak: [21, 28], until: [705, 771] }, first: true, note: "Рвётся позже измеренного. Разрыв до конца не досчитан: останавливаемся на первом надрыве." },
    { pace: 1.6e-5, grain: 0.007, digits: 3, known: { peak: [12.5, 12.5], until: [0.031, 0.031] }, note: "Растягивается на 0,04 мм, глазом не видно. Лопается сразу." },
  ] },
  { title: "Сжатие", axes: { across: "сжатие, %", up: "МПа" }, across: 100, up: 1e-6, loads: true, spared: 0.7, peak: "Наибольшее напряжение, МПа", until: "Сжатие до разрушения, %", apart: 0.09, trials: [
    { pace: 6e-5, fast: 133, grain: 0.008, digits: 0, known: { curve: squeezed((e) => 260 * (1 + 230 * e) ** 0.19) }, at: 30, end: 40, real: "по формуле", note: "Рыжая кривая – формула с теми же числами стали и тем же трением о плиты, что у нас. Это проверка счёта, не опыт." },
    { pace: 6e-5, fast: 133, grain: 0.008, digits: 0, known: { curve: squeezed((e) => 26.4 * e ** 0.28) }, at: 30, end: 40, real: "по формуле", note: "Рыжая кривая – измеренный чистый свинец с поправкой на трение о плиты; по ней взято и наше упрочнение." },
    { pace: 0.008, grain: 0.01, digits: 0, known: { curve: Array.from({ length: 21 }, (_, k) => { const l = 1 - k * 0.02; return [k * 2, pressed(k * 0.02, 0.27 * (1 / l ** 2 - l))] as const; }) }, at: 30, end: 40, real: "по формуле", note: "Рыжая кривая – формула с тем же числом резины и тем же трением о плиты, что у нас. Это проверка счёта, не опыт." },
    { pace: 2.5e-5, grain: 0.008, digits: 2, known: { peak: [183, 183], until: [0.45, 0.45] }, note: "Прочность сошлась, но её закон знает заранее. Сила упала на треть – опыт кончен, как у лабораторного пресса. Вид излома не сошёлся: в жизни гранит колется вдоль и разлетается, у нас мнётся на месте." },
  ] },
  { title: "Гильотина", axes: { across: "ход ножа, % толщины", up: "МПа" }, across: 100, up: 1e-6, loads: true, first: true, peak: "Сила до первого надрыва, МПа", apart: 0.12, trials: [
    { pace: 0.02, grain: 0.003, digits: 0, known: { peak: [285, 356] }, note: "Сила пока велика, примерно в 1,6–2 раза. После надрыва считается медленно, до конца – несколько минут." },
    { pace: 0.02, grain: 0.003, digits: 0, known: { peak: [9, 13] }, note: "Не сошлось. Рвётся слишком поздно, на двух третях толщины, и сила вдвое больше измеренной. Когда свинец рвётся на сдвиг, измеренного не нашли." },
    { pace: 0.02, grain: 0.005, digits: 0, known: {}, note: "Прогибается и тянется за ножом. Разрыв резины до конца ещё не считаем, поэтому она остаётся целой." },
    { pace: 0.02, fast: 0.1, grain: 0.004, digits: 1, known: {}, note: "Почти не гнётся и раскалывается, едва нож нажал. С чем сравнить силу, пока не нашли. Показ замедлен в 10 раз." },
  ] },
  { title: "Выстрел", axes: { across: "от касания, мс", up: "мм" }, across: 1e3, up: 1e3, loads: false, peak: "Глубина, мм", extra: ["Отскочил, м/с", 1], apart: 0.12, trials: [
    { pace: 300, fast: 1 / 5000, grain: 0.0025, digits: 2, known: {}, note: "Стальной шар 9 мм, 300 м/с. Вмятина. С опытом ещё не сверено." },
    { pace: 300, fast: 1 / 5000, grain: 0.0025, digits: 2, known: {}, note: "Стальной шар 9 мм, 300 м/с. Воронка, шар почти останавливается. С опытом ещё не сверено." },
    { pace: 20, fast: 1 / 500, grain: 0.004, digits: 1, known: {}, note: "Здесь только 20 м/с: быстрее 30 шар у нас проскакивает резину насквозь почти без сопротивления, это ошибка счёта." },
    { pace: 300, fast: 1 / 5000, grain: 0.0025, digits: 2, known: {}, note: "Стальной шар 9 мм, 300 м/с. Воронка и осколки. С опытом ещё не сверено." },
  ] },
];
