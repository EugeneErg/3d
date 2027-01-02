import { FLOUR, SILT, SMOKE, SOOT, WATER, type Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import { PAINT, TILE } from "../matter/looks";
import { bricks, dig, passages } from "./passages";
import type { Recipe } from "./recipe";
import type { Tool } from "./scene";

// Сцены с тем, что несёт воздух.
/** Чем дуют: что, сколько граммов в секунду, какой температуры, К. */
const puff = (title: string, stuff: Substance, grams: number, warmth: number, speed: number, up = true): Tool => ({ title, kind: "breathe", stuff, rate: grams / 1000, radius: 0.03, warmth, speed, up });

/** Дым, пар, мука и песок в одной комнате: закон один, разница – в размере крупинок. Снизу тлеет палочка. */
export function airs(): Recipe {
  const wide = 0.5, high = 0.55;
  return {
    name: "Дым, пар и пыль", hint: "Снизу тлеет дымок. Выберите, что выдохнуть, и коснитесь места. Дым висит, мука медленно оседает, песок падает сразу, пар тает в сухом воздухе. Рукой воздух можно взбить.",
    vessel: [wide, high, wide], cell: 0.01, around: 1, above: 0, top: "lid", liquid: { warmth: 293, depth: 0 },
    puffs: [{ stuff: SMOKE, at: [0.223, 0.02, 0.263], radius: 0.02, speed: [0, 0.25, 0], warmth: 420, rate: 8e-7 }],
    tools: [puff("Дым", SMOKE, 0.02, 330, 0.5), puff("Копоть", SOOT, 0.02, 450, 0.6), puff("Пар", WATER, 0.5, 372, 0.8), puff("Мука", FLOUR, 6, 293, 0.8), puff("Мелкий песок", SILT, 60, 293, 1)],
    view: { look: [wide / 2 + 0.05, 0.27, wide / 2 + 0.05], distance: 1.12, turn: 0.5, tilt: 0.12 },
  };
}

/** Стоячий лабиринт из шести ходов в ширину и в высоту, вокруг – воздух. Внизу слева вход, там дымит и тихо дует вентилятор; выход наверху справа. */
export function smokeMaze(seed = 25, fan = 0.25): Recipe {
  const n = 6, pitch = 5, cell = 0.01, side = 6, under = 8, all = n * pitch + 1, deep = 0.06, plan = passages(all, all, n, pitch, seed, [0, 0]), at = (v: [number, number], z: number): Vec3 => [(side + v[0]) * cell, (under + v[1]) * cell, z];
  dig(plan, 1, pitch, 0, 1); dig(plan, (n - 1) * pitch + 1, n * pitch, all - 1, all);
  const wide = (all + 2 * side) * cell, high = (all + 2 * under) * cell;
  return {
    name: "Дым в лабиринте", hint: "Дымит внизу слева, там же тихо дует вентилятор. Выход наверху справа. Смотрите, зайдёт ли дым в тупики и спустится ли там, где путь ведёт вниз.",
    vessel: [wide, high, deep], cell, around: 1, above: 0, top: "lid", liquid: { warmth: 293, depth: 0 },
    blocks: bricks(plan).map(({ low, high: top }) => ({ look: PAINT, low: at(low, 0), high: at(top, deep) })),
    puffs: [{ stuff: SMOKE, at: [(side + 1 + (pitch - 1) / 2) * cell, (under + 1) * cell, deep / 2], radius: 0.03, speed: [0, fan, 0], warmth: 303, rate: 1e-6 }],
    tools: [puff("Дым", SMOKE, 0.004, 303, 0.3), puff("Копоть", SOOT, 0.002, 303, 0.3), puff("Мука", FLOUR, 2, 293, 0.3)],
    view: { look: [wide / 2 + 0.02, high / 2 + 0.01, deep / 2], distance: 1.05, turn: 0.18, tilt: 0.06 },
  };
}

/** Три площадки ступенями. На верхней дымит холодным: такой дым тяжелее воздуха. */
export function steps(): Recipe {
  const wide = 0.9, high = 0.5, deep = 0.2, shelf = (from: number, to: number, y: number) => ({ look: PAINT, low: [from, y, 0] as Vec3, high: [to, y + 0.01, deep] as Vec3 });
  return {
    name: "Дым по ступеням", hint: "Дым на верхней площадке холодный, тяжелее воздуха: он стекает с площадки на площадку, а по дороге греется и редеет. Тёплый дым из того же места уйдёт вверх – выдохните и сравните.",
    vessel: [wide, high, deep], cell: 0.01, around: 1, above: 0, top: "lid", liquid: { warmth: 293, depth: 0 },
    blocks: [shelf(0, 0.24, 0.29), shelf(0.2, 0.5, 0.19), shelf(0.46, 0.78, 0.09)],
    puffs: [{ stuff: SMOKE, at: [0.07, 0.35, deep / 2], radius: 0.045, speed: [0.1, 0, 0], warmth: 213, rate: 4e-6 }],
    tools: [puff("Холодный дым", SMOKE, 0.01, 213, 0.1), puff("Тёплый дым", SMOKE, 0.01, 343, 0.1), puff("Мука", FLOUR, 4, 293, 0.1), puff("Мелкий песок", SILT, 60, 293, 0.1)],
    view: { look: [wide / 2 + 0.02, 0.22, deep / 2], distance: 1.3, turn: 0.35, tilt: 0.14 },
  };
}

/** Коптилка у белой стены под козырьком, сверху открыто. Копоть садится там, где горячее касается холодного. */
export function sooty(): Recipe {
  const wide = 0.3, high = 0.36, deep = 0.2, thick = 0.01, under = 0.28;
  return {
    name: "Копоть на стене", hint: "Огонёк коптит у белой стены, над ним козырёк, сверху открыто. Стена холодная, и горячая копоть на неё садится: подождите минуту. Холодная почти не пачкает – выдохните и сравните.",
    vessel: [wide, high, deep], cell: 0.01, around: 1, above: 4, top: "open", liquid: { warmth: 293, depth: 0 },
    blocks: [{ look: TILE, low: [0, 0, deep - thick], high: [wide, high, deep] }, { look: TILE, low: [0.08, under, 0.1], high: [0.22, under + thick, deep - thick] }],
    puffs: [{ stuff: SOOT, at: [wide / 2, 0.06, deep - 0.03], radius: 0.02, speed: [0, 0.4, 0], warmth: 900, rate: 2e-6 }],
    tools: [puff("Горячая копоть", SOOT, 0.005, 700, 0.5), puff("Холодная копоть", SOOT, 0.005, 293, 0.5), puff("Пар", WATER, 0.3, 372, 0.6), puff("Мука", FLOUR, 3, 293, 0.5)],
    view: { look: [wide / 2 + 0.02, 0.18, deep / 2], distance: 0.85, turn: Math.PI + 0.35, tilt: 0.02 },
  };
}
