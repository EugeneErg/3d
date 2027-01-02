import { FLOUR, SILT, SMOKE, SOOT, WATER, type Substance } from "../matter/substances";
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
