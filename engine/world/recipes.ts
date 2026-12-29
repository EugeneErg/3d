import { GLASS, GRANITE, PINE, STEEL, WATER } from "../matter/substances";
import type { Substance } from "../matter/substances";
import type { Vec3 } from "../math/vector";
import type { Recipe } from "./recipe";
import type { Tool } from "./scene";

// Сцены старой страницы «Вещество»: те же размеры, температуры и вопросы.
const jet = (title: string, warmth: number, radius: number, speed: number): Tool => ({ title, kind: "pour", stuff: WATER, warmth, radius, speed });
const rain = jet("Лить воду 17°", 290, 0.012, 1.2), cold = jet("Лить воду 1°", 274, 0.02, 1.5), scald = jet("Кипяток 99°", 372, 0.012, 1.2), needle = jet("Тонкая струя 95°", 368, 0.007, 2.5);
const iceBall = (radius: number, speed: number): Tool => ({ title: "Бросить лёд −20°", kind: "throw", stuff: WATER, radius, speed, warmth: 253 });
const steelBall = (radius: number, speed: number): Tool => ({ title: "Бросить сталь", kind: "throw", stuff: STEEL, radius, speed, warmth: 293 });
const hotBall = (radius: number, speed: number): Tool => ({ title: "Бросить раскалённую сталь 1100°", kind: "throw", stuff: STEEL, radius, speed, warmth: 1373 });
const frost: Tool = { title: "Воздух −60°", kind: "air", warmth: 213 }, bitter: Tool = { title: "Воздух −150°", kind: "air", warmth: 123 }, thaw: Tool = { title: "Воздух 200°", kind: "air", warmth: 473 };

const pillar = (stuff: Substance, i: number) => ({ stuff, half: [0.09, 0.324, 0.108] as Vec3, at: [0.252 + i * 0.378, 0.324, 0.504] as Vec3, warmth: stuff === WATER ? 268 : 293 });

export const RECIPES: Record<string, Recipe> = {
  blow: {
    name: "Удар", hint: "Гранит, лёд, стекло, сталь, гранит. Коснитесь столба: полетит стальной шар, 33 кг, 11 м/с.", vessel: [2.016, 1.224, 1.26], cell: 0.036, around: 1, above: 0, pane: { thick: 0.02 }, shapes: { shards: 256, crumb: 0.04 }, view: { distance: 2.9, turn: -2.72, look: [1.15, 0.36, 0.65] },
    bodies: [GRANITE, WATER, GLASS, STEEL, GRANITE].map(pillar),
    tools: [{ title: "Бросить стальной шар", kind: "throw", stuff: STEEL, radius: 0.1, speed: 11, warmth: 293, straight: true }],
  },
  float: {
    name: "Вода и тела", hint: "Сосна плавает, стекло и гранит тонут. Бросьте стальной шар или качните воду пальцем.", vessel: [1.008, 0.684, 0.612], cell: 0.036, liquid: { depth: 0.306, warmth: 293 }, spare: 20, shapes: { shards: 128, crumb: 0.04 },
    bodies: [
      { stuff: PINE, half: [0.14, 0.05, 0.08], at: [0.2, 0.42, 0.3] }, { stuff: PINE, half: [0.05, 0.05, 0.05], at: [0.24, 0.56, 0.33] },
      { stuff: GLASS, half: [0.07, 0.03, 0.07], at: [0.5, 0.45, 0.3] }, { stuff: GRANITE, half: [0.08, 0.08, 0.08], at: [0.82, 0.45, 0.3] },
    ],
    tools: [steelBall(0.05, 4), { title: "Бросить сосновый шар", kind: "throw", stuff: PINE, radius: 0.07, speed: 3, warmth: 293 }],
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
};
