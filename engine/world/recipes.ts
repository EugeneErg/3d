import { DYED, GLASS, GLYCERIN, GRANITE, HONEY, LEAD, PINE, RUBBER, STEEL, WATER } from "../matter/substances";
import { spoutOf } from "../laws/flow";
import type { Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Recipe } from "./recipe";
import type { Tool } from "./scene";
import { EARTH } from "./usual";

// Сцены старой страницы «Вещество»: те же размеры, температуры и вопросы.
const jet = (title: string, warmth: number, radius: number, speed: number, stuff = WATER): Tool => ({ title, kind: "pour", stuff, warmth, radius, speed });
/** Кувшин: скорость струи не назначена, она следует из вязкости. head – высота жидкости над носиком, м. */
const jug = (title: string, radius: number, head: number, stuff: Substance, warmth = 293): Tool => jet(title, warmth, radius, spoutOf(stuff, warmth, radius, head, EARTH), stuff);
const rain = jet("Лить воду 17°", 290, 0.012, 1.2), cold = jet("Лить воду 1°", 274, 0.02, 1.5), scald = jet("Кипяток 99°", 372, 0.012, 1.2), needle = jet("Тонкая струя 95°", 368, 0.007, 2.5);
const iceBall = (radius: number, speed: number): Tool => ({ title: "Бросить лёд −20°", kind: "throw", stuff: WATER, radius, speed, warmth: 253 });
const steelBall = (radius: number, speed: number): Tool => ({ title: "Бросить сталь", kind: "throw", stuff: STEEL, radius, speed, warmth: 293 });
const fastSteel = (radius: number, speed: number): Tool => ({ ...steelBall(radius, speed), title: `Бросить сталь ${speed} м/с` });
const hotBall = (radius: number, speed: number): Tool => ({ title: "Бросить раскалённую сталь 1100°", kind: "throw", stuff: STEEL, radius, speed, warmth: 1373 });
const frost: Tool = { title: "Воздух −60°", kind: "air", warmth: 213 }, bitter: Tool = { title: "Воздух −150°", kind: "air", warmth: 123 }, thaw: Tool = { title: "Воздух 200°", kind: "air", warmth: 473 };

export const RECIPES: Record<string, Recipe> = {
  pillars: {
    name: "Шар и столбы", hint: "Коснитесь столба: полетит стальной шар, 33 кг. Палец поворачивает.", vessel: [2.376, 1.404, 1.008], cell: 0.036, around: 1, above: 0, pane: { thick: 0.02 }, shapes: { fine: 0.035, rough: 0.1 },
    view: { distance: 3.1, turn: 0.12, tilt: 0.3, look: [1.23, 0.45, 0.54] },
    bodies: [GRANITE, WATER, GLASS, STEEL, LEAD, RUBBER].map((stuff, k) => ({ stuff, half: [0.09, 0.32, 0.12] as Vec3, at: [0.24 + 0.38 * k, 0.32, 0.5] as Vec3, warmth: stuff === WATER ? 268 : 293 })),
    tools: [11, 7, 3, 16].map((speed): Tool => ({ title: `Шар ${speed} м/с`, kind: "throw", stuff: STEEL, radius: 0.1, speed, warmth: 293, straight: true })),
  },
  cubes: {
    name: "Четыре куба", hint: "Коснитесь куба: сверху упадёт стальной шар, 4 кг. Палец поворачивает.", vessel: [0.6, 0.48, 0.6], cell: 0.03, around: 1, above: 0, pane: { thick: 0.008 }, shapes: { fine: 0.012, rough: 0.1 },
    view: { distance: 1.2, turn: 0.5, tilt: 0.4, look: [0.36, 0.14, 0.36] },
    bodies: [GRANITE, STEEL, LEAD, RUBBER].map((stuff, k) => ({ stuff, half: [0.05, 0.05, 0.05] as Vec3, at: [0.3 + (k & 1 ? 0.13 : -0.13), 0.05, 0.3 + (k & 2 ? 0.13 : -0.13)] as Vec3 })),
    tools: [10, 6, 20, 40].map((speed): Tool => ({ title: `Шар ${speed} м/с`, kind: "throw", stuff: STEEL, radius: 0.05, speed, warmth: 293 })),
  },
  float: {
    name: "Вода и тела", hint: "Выберите шар и коснитесь гранита или доски: на 12 м/с они колются и под водой. Без шара палец качает воду.", vessel: [1.008, 0.684, 0.612], cell: 0.036, liquid: { depth: 0.306, warmth: 293 }, spare: 20, shapes: { fine: 0.02, rough: 0.06 },
    bodies: [
      { stuff: PINE, half: [0.14, 0.05, 0.08], at: [0.2, 0.42, 0.3] }, { stuff: PINE, half: [0.05, 0.05, 0.05], at: [0.24, 0.56, 0.33] },
      { stuff: GLASS, half: [0.07, 0.03, 0.07], at: [0.5, 0.45, 0.3] }, { stuff: GRANITE, half: [0.08, 0.08, 0.08], at: [0.82, 0.45, 0.3] },
    ],
    tools: [fastSteel(0.05, 4), fastSteel(0.05, 12), { title: "Бросить сосновый шар", kind: "throw", stuff: PINE, radius: 0.07, speed: 3, warmth: 293 }],
  },
  water: {
    name: "Вода", hint: "Лёд, сосна и гранит падают в воду 20°.", vessel: [1.008, 0.684, 0.612], cell: 0.036, hurry: 60, liquid: { depth: 0.306, warmth: 293 }, spare: 60,
    bodies: [
      { stuff: WATER, half: [0.1, 0.08, 0.1], at: [0.2, 0.42, 0.3], warmth: 263 },
      { stuff: PINE, half: [0.14, 0.05, 0.08], at: [0.52, 0.45, 0.3] },
      { stuff: GRANITE, half: [0.08, 0.08, 0.08], at: [0.84, 0.45, 0.3] },
    ],
    tools: [bitter, cold, needle, frost, thaw],
  },
  pool: {
    name: "Бассейн", hint: "Бросьте лёд, лейте воду, меняйте воздух в комнате.", vessel: [0.9, 0.756, 0.72], cell: 0.036, hurry: 10, liquid: { depth: 0.288, warmth: 293 }, spare: 60,
    tools: [iceBall(0.09, 4), steelBall(0.07, 4), hotBall(0.07, 4), rain, bitter, frost],
  },
  still: {
    name: "Вода и шары", hint: "Спокойная вода 20°. Бросьте стальной шар или ледяной.", vessel: [0.4, 0.3, 0.2], cell: 0.0125, liquid: { depth: 0.1, warmth: 293 }, spare: 6,
    tools: [steelBall(0.035, 2), hotBall(0.035, 2), iceBall(0.035, 2), rain],
  },
  thaw: {
    name: "Таяние", hint: "Лёд, 25 кг, на стальной плите в 200°.", vessel: [0.9, 0.7, 0.8], cell: 0.035, hurry: 5, spare: 20,
    bodies: [{ stuff: STEEL, half: [0.33, 0.05, 0.28], at: [0.45, 0.05, 0.4], warmth: 473 }, { stuff: WATER, half: [0.15, 0.15, 0.15], at: [0.45, 0.25, 0.4], warmth: 263 }],
    tools: [steelBall(0.08, 6)],
  },
  ice: {
    name: "Лёд", hint: "Ледяная плита, −30°, на гранитных опорах. Горячая вода понемногу её проест, холодная примёрзнет.", vessel: [0.99, 0.69, 0.81], cell: 0.036, hurry: 60, spare: 100,
    bodies: [
      { stuff: GRANITE, half: [0.075, 0.105, 0.255], at: [0.165, 0.105, 0.405], warmth: 273 }, { stuff: GRANITE, half: [0.075, 0.105, 0.255], at: [0.825, 0.105, 0.405], warmth: 273 },
      { stuff: WATER, half: [0.345, 0.06, 0.24], at: [0.495, 0.27, 0.405], warmth: 243 },
    ],
    tools: [needle, cold, bitter, frost, thaw, steelBall(0.08, 5)],
  },
  rime: {
    name: "Наледь", hint: "Стальная плита −170°. Лейте на неё воду: она застынет там, где легла.", vessel: [0.4, 0.35, 0.3], cell: 0.015, hurry: 10, spare: 12,
    bodies: [{ stuff: STEEL, half: [0.1, 0.0375, 0.1], at: [0.2, 0.0375, 0.15], warmth: 103 }],
    tools: [rain, scald],
  },
  fill: {
    name: "Налить в пустой бак", hint: "Коснитесь дна и держите: польётся. Отпустите – вода должна разойтись ровно и успокоиться.", vessel: [0.5, 0.3, 0.35], cell: 0.0125, spare: 20, liquid: { stuff: DYED, warmth: 293 },
    view: { distance: 0.95, turn: 0.5, tilt: 0.5, look: [0.28, 0.06, 0.2] },
    tools: [jug("Лить воду", 0.01, 0.073, DYED), jug("Лить глицерин", 0.01, 0.073, GLYCERIN), jug("Лить мёд", 0.01, 0.073, HONEY)],
  },
  shelf: {
    name: "Через край", hint: "Коснитесь полки и держите: нальётся и потечёт через край.", vessel: [0.4, 0.3, 0.25], cell: 0.0125, spare: 10, liquid: { stuff: DYED, warmth: 293 }, blocks: [{ low: [0, 0.175, 0], high: [0.2, 0.1875, 0.25] }],
    view: { distance: 0.85, turn: 0.75, tilt: 0.25, look: [0.25, 0.13, 0.16] }, tools: [jug("Лить мёд", 0.01, 0.073, HONEY), jug("Лить воду", 0.01, 0.073, DYED), jug("Лить глицерин", 0.01, 0.073, GLYCERIN)],
  },
};
