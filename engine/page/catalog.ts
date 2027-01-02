import { BEADS, DYED, GLYCERIN, GRANITE, GRAVEL, HONEY, INK, LEAD, MILK, OIL, RUBBER, SAND, STEEL, SUBSTANCES, WATER, WHEAT, type Substance } from "../matter/substances";
import { bench } from "../world/bench";
import { maze } from "../world/maze";
import { names, tests } from "../world/lab";
import { cook, type Top } from "../world/recipe";
import { RECIPES } from "../world/recipes";
import type { Scene } from "../world/scene";
import { glass, heap, slump, strew, tower } from "../world/heaps";
import { airs, smokeMaze, sooty, steps } from "../world/airs";
import { ball, bars, calm, duo, forge, gale, pot, spread, wave, type Case, type Stand } from "../world/trials";

/** Вопрос меню: как зовётся и из чего выбирать. Первый ответ – обычный, если не сказано иначе. */
export interface Ask { title: string; answers: Record<string, unknown>; usual?: string }
const ask = <T>(title: string, answers: Record<string, T>, usual?: string) => ({ title, answers, ...(usual ? { usual } : {}) });
export const SIZES = [30_000, 60_000, 90_000, 120_000, 250_000, 500_000];
/** Из чего бывают бруски. */
const HARD = Object.fromEntries([STEEL, LEAD, RUBBER, GRANITE].map(s => [s.name, s]));
/** Какие жидкости сводим вместе. */
const LIQUIDS = { "Вода": WATER, "Синяя вода": DYED, "Масло": OIL, "Молоко": MILK, "Красная краска": INK, "Глицерин": GLYCERIN, "Мёд": HONEY };
export const ASKS = {
  many: ask("Частиц", Object.fromEntries(SIZES.map(n => [`${n / 1000} тыс.`, n])), "120 тыс."),
  what: ask<Substance>("Вещество", Object.fromEntries(SUBSTANCES.map(s => [s.name, s]))),
  case: ask<Case>("Опыт", { "Растопить": "melt", "Заморозить": "freeze", "Окунуть холодное": "dip", "Налить на холодное": "pour", "Бросить кусок": "drop" }),
  /** Сколько тепла идёт через дно, Вт/м². Домашняя конфорка – примерно средний. */
  fire: ask("Огонь", { "Слабый огонь": 10_000, "Средний огонь": 25_000, "Сильный огонь": 80_000 }, "Средний огонь"),
  top: ask<Top>("Верх", { "Холодная крышка": "lid", "Сетка сверху": "mesh", "Верх открыт": "open" }),
  dry: ask("Испарение", { "Испаряется": 1, "Без испарения": 0 }),
  one: ask<Substance>("Первый", HARD, "Свинец"), two: ask<Substance>("Второй", HARD, "Свинец"),
  rush: ask("Скорость каждого", { "3 м/с": 3, "6 м/с": 6, "10 м/с": 10, "15 м/с": 15 }, "10 м/с"), how: ask("Как", { "Торцами": false, "Второй поперёк": true }),
  first: ask<Substance>("Жидкость", LIQUIDS), second: ask<Substance>("Вторая жидкость", LIQUIDS, "Масло"), stand: ask<Stand>("Вторая стоит", { "снизу": "under", "сверху": "over", "рядом": "beside" }),
  ratio: ask<number | null>("Вторая тяжелее или легче", { "Плотность как в жизни": null, "Одинаковая плотность": 1, "Вторая легче на 10 %": 0.9, "Вторая тяжелее на 10 %": 1.1 }),
  /** Плотность шара, кг/м³. */
  ball: ask("Шар", { "Пробка, 240": 240, "Дерево, 600": 600, "Лёд, 917": 917, "Как вода, 998": 998, "Чуть тяжелее воды, 1050": 1050, "Как мёд, 1420": 1420, "Стекло, 2500": 2500, "Сталь, 7870": 7870 }, "Дерево, 600"),
  grains: ask<Substance>("Зёрна", { "Песок": SAND, "Стеклянные шарики": BEADS, "Пшеница": WHEAT, "Щебень": GRAVEL }),
  /** Что в часах: вода – для сравнения. */
  runs: ask<Substance>("В часах", { "Песок": SAND, "Стеклянные шарики": BEADS, "Пшеница": WHEAT, "Щебень": GRAVEL, "Вода, для сравнения": DYED }),
  /** Ветер, м/с. */
  wind: ask("Ветер", { "Штиль": 0, "Слабый, 5 м/с": 5, "Сильный, 12 м/с": 12, "Шторм, 25 м/с": 25, "Ураган, 40 м/с": 40 }, "Шторм, 25 м/с"),
  trial: ask("Испытание", Object.fromEntries(tests.map((t, k) => [t.title, k]))), sample: ask<number | null>("Образец", { ...Object.fromEntries(names.map((n, k) => [n, k])), "Все сразу": null }),
} satisfies Record<string, Ask>;
export type AskName = keyof typeof ASKS;
export type Answers = { [K in AskName]: (typeof ASKS)[K]["answers"][string] };

/** Сцена в меню: что спросить, что выбрать заранее, при каком свете показать и как собрать. Новая сцена – новая строка, меню о ней знать не нужно. */
export interface Entry { title: string; asks?: AskName[]; usual?: Partial<Record<AskName, string>>; /** Тёмная комната с фонарём: на белом небе пара не видно. */ dark?: boolean; make(a: Answers): Scene }
export const CATALOG: Record<string, Entry> = {
  wave: { title: "Волна", asks: ["many"], make: a => cook(wave(a.many)) },
  spread: { title: "Вода, масло, глицерин, мёд", make: () => cook(spread([DYED, OIL, GLYCERIN, HONEY], 0.005)) },
  duo: { title: "Две жидкости", asks: ["first", "second", "stand", "ratio"], usual: { first: "Синяя вода" }, make: a => cook(duo(a.first, a.second, a.ratio, a.stand)) },
  ball: { title: "Шар в жидкости", asks: ["first", "ball"], make: a => cook(ball(a.first, a.ball)) },
  gale: { title: "Ветер и шторм", asks: ["wind"], make: a => cook(gale(a.wind)) },
  air: { title: "Дым, пар и пыль", dark: true, make: () => cook(airs()) },
  smoke: { title: "Дым в лабиринте", dark: true, make: () => cook(smokeMaze()) },
  steps: { title: "Дым по ступеням", dark: true, make: () => cook(steps()) },
  sooty: { title: "Копоть на стене", make: () => cook(sooty()) },
  strew: { title: "Насыпать", asks: ["grains"], make: a => cook(strew(a.grains)) },
  heap: { title: "Куча", asks: ["grains"], make: a => cook(heap(a.grains)) },
  glass: { title: "Песочные часы", asks: ["runs"], make: a => cook(glass(a.runs)) },
  slump: { title: "Обвал: как в опыте", asks: ["grains"], usual: { grains: "Стеклянные шарики" }, make: a => cook(slump(a.grains)) },
  tower: { title: "Насыпать на платформу", asks: ["grains"], usual: { grains: "Песок" }, make: a => cook(tower(a.grains)) },
  calm: { title: "Покой", asks: ["many"], make: a => cook(calm(a.many)) },
  // В кастрюле крышка собирала бы пар. В вакууме пар должен уходить, иначе давление сразу вырастет и кипение кончится.
  pot: { title: "Кипение", asks: ["what", "fire", "top"], usual: { top: "Верх открыт" }, dark: true, make: a => cook(pot(a.what, 1, a.what.boils - 1.5, a.fire, a.top)) },
  void: { title: "Вакуум", asks: ["what", "top", "dry"], usual: { top: "Сетка сверху" }, dark: true, make: a => cook(pot({ ...a.what, volatile: a.dry }, 0, 293, 0, a.top)) },
  forge: { title: "Застывание", asks: ["what", "case"], make: a => cook(forge(a.what, a.case)) },
  bars: { title: "Два бруска", asks: ["one", "two", "rush", "how"], make: a => cook(bars(a.one, a.two, a.rush, a.how)) },
  lab: { title: "Испытания: у нас и в жизни", asks: ["trial", "sample"], make: a => bench(a.trial, a.sample) },
  maze: { title: "Лабиринт", make: () => maze(7) },
  ...Object.fromEntries(Object.entries(RECIPES).map(([id, r]): [string, Entry] => [id, { title: r.name, make: () => cook(r) }])),
};
