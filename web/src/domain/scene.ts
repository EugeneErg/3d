import type { FlowScene } from "./flow.ts";
import { paraffin, water } from "./flow.ts";
import type { Pool, StiffBody, Tool } from "./stiff.ts";
import { glass, granite, ice, iron, lead, mirror, oil, rubber, sand, spirit, steel as rigidSteel, wax, wood } from "./stiff.ts";
import type { Vector } from "./vector.ts";

/** Gravity has no direction of its own: it comes from planets. */
export interface Planet {
  readonly centre: Vector;
  /** G * mass, m^3/s^2 */
  readonly pull: number;
}

export interface AnyScene {
  readonly title: string;
  readonly hint: string;
  /** Inner size of the vessel, metres. */
  readonly vessel: Vector;
  readonly planets: readonly Planet[];
  /** How many times faster than in nature heat spreads: otherwise ice on a hot plate melts for minutes. */
  readonly heatPace: number;
}

/** Matter that is whole until it breaks, grains, and water. */
export interface StiffScene extends AnyScene {
  readonly kind: "stiff";
  readonly bodies: readonly StiffBody[];
  readonly pools: readonly Pool[];
  /** Size of a cell of the water grid, metres. Absent: there is no water. */
  readonly waterCell?: number;
  /** Water leaves through the floor. */
  readonly drain?: boolean;
  /** No floor, no walls, no air and no light but the sun's. */
  readonly space?: boolean;
  /** The constant of gravity between all bodies, m3 / (kg s2). In life 6.7e-11: on a table it cannot be seen. */
  readonly attraction?: number;
  /** The jet stops when there is so much water, litres. */
  readonly mostWater?: number;
  readonly tools?: readonly Tool[];
  /** What flies at a touch: a steel ball. */
  readonly ball?: { readonly radius: number; readonly speed: number };
}

/** A rope between two points that can be dragged. */
export interface RopeScene extends AnyScene {
  readonly kind: "rope";
  readonly from: Vector;
  readonly to: Vector;
  readonly length: number;
  readonly line: number;
  /** A small planet to try instead of the Earth. */
  readonly small: Planet & { readonly radius: number };
}

export type Scene = StiffScene | RopeScene | FlowScene;

const earth: Planet = { centre: [0, -6.371e6, 0], pull: 9.81 * 6.371e6 ** 2 };
const vessel: Vector = [2, 1.4, 1];

const ground = { planets: [earth], heatPace: 1 } as const;
const frost: Tool = { title: "Мороз −60°", air: { temperature: 213, touch: 120 } };
const freeze: Tool = { title: "Заморозить сразу", freeze: -60 };
const cold: Tool = { title: "Лить воду 1°", jet: { temperature: 274, radius: 0.02, speed: 1.5 } };
const rain: Tool = { title: "Полить", jet: { temperature: 290, radius: 0.012, speed: 1.2 } };
const needle: Tool = { title: "Тонкая струя 95°", jet: { temperature: 368, radius: 0.007, speed: 2.5 } };
const thaw: Tool = { title: "Разморозка, воздух 200°", air: { temperature: 473, touch: 120 } };
const wind: Tool = { title: "Ветер 40 м/с (магия)", wind: { speed: 40, radius: 0.18 } };
const pool = (title: string, bath: number): Tool => ({ title, bath });
const iceBall: Tool = { title: "Бросать лёд −20°", ball: { stuff: ice, radius: 0.09, speed: 4, temperature: 253 } };
const hotBall: Tool = { title: "Бросать железо 1100°", ball: { stuff: iron, radius: 0.07, speed: 3, temperature: 1373 } };
const torch: Tool = { title: "Горелка", torch: true };
const breeze: Tool = { title: "Дуть 4 м/с (магия)", wind: { speed: 4, radius: 0.12 } };
const slow: Tool = { title: "Дробь 150 м/с", ball: { stuff: rigidSteel, radius: 0.01, speed: 150, temperature: 293 } };
const heavy: Tool = { title: "Ядро 9 кг, 12 м/с", ball: { stuff: rigidSteel, radius: 0.065, speed: 12, temperature: 293 } };
const iceBall_: Tool = { title: "Бросать лёд −20°", ball: { stuff: ice, radius: 0.035, speed: 2, temperature: 253 } };
const pillar: Vector = [0.09, 0.32, 0.12];

export const scenes = {
  blow: {
    kind: "stiff", title: "Удар", ...ground, vessel, waterCell: 0.036, ball: { radius: 0.1, speed: 11 },
    hint: "Гранит, лёд, стекло и сталь с настоящей прочностью. Коснитесь столба: полетит стальной шар, 33 кг, 11 м/с.",
    bodies: [granite, ice, glass, rigidSteel, granite].map((stuff, i): StiffBody => ({ stuff, shape: { kind: "box", half: pillar }, centre: [0.24 + i * 0.38, 0.32, 0.5], temperature: stuff === ice ? 268 : 293 })),
    pools: [],
    tools: [wind],
  },
  fire: {
    kind: "stiff", title: "Костёр", planets: [earth], heatPace: 6, vessel: [0.62, 0.92, 0.62], waterCell: 0.03, ball: { radius: 0.04, speed: 4 },
    hint: "Возьмите горелку и коснитесь дерева. Сухая сосна греется, выделяет газ, газ горит. Дерево греется и выгорает в 6 раз быстрее, чем в жизни. Залейте водой. При свете лампы огонь виден лучше.",
    bodies: [
      ...Array.from({ length: 5 }, (_, layer) => [-1, 0, 1].map((k): StiffBody => {
        const y = 0.0155 + layer * 0.031, off = k * 0.085;
        return layer % 2
          ? { stuff: wood, shape: { kind: "box", half: [0.13, 0.015, 0.015] }, centre: [0.31, y, 0.31 + off] }
          : { stuff: wood, shape: { kind: "box", half: [0.015, 0.015, 0.13] }, centre: [0.31 + off, y, 0.31] };
      })).flat(),
      { stuff: granite, shape: { kind: "box", half: [0.06, 0.03, 0.06] }, centre: [0.31, 0.187, 0.31] },
    ],
    pools: [],
    tools: [torch, rain, breeze],
  },
  brand: {
    kind: "stiff", title: "Железо", planets: [earth], heatPace: 6, vessel: [0.9, 0.7, 0.4], waterCell: 0.03, ball: { radius: 0.04, speed: 3 },
    hint: "Три одинаковых куска железа, 1100°: на доске, на льду и на граните. Что будет дальше, решают свойства: дерево обуглится и загорится, лёд растает. Тепло идёт в 6 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: wood, shape: { kind: "box", half: [0.12, 0.025, 0.1] }, centre: [0.16, 0.0255, 0.2] },
      { stuff: ice, shape: { kind: "box", half: [0.1, 0.06, 0.1] }, centre: [0.45, 0.0605, 0.2], temperature: 268 },
      { stuff: granite, shape: { kind: "box", half: [0.1, 0.025, 0.1] }, centre: [0.74, 0.0255, 0.2] },
      ...([[0.16, 0.052], [0.45, 0.122], [0.74, 0.052]] as const).map(([x, y]): StiffBody => ({ stuff: iron, shape: { kind: "box", half: [0.035, 0.035, 0.035] }, centre: [x, y + 0.035, 0.2], temperature: 1373 })),
    ],
    pools: [],
    tools: [rain, breeze, hotBall],
  },
  foundry: {
    kind: "stiff", title: "Плавка", planets: [earth], heatPace: 10, vessel: [0.9, 0.5, 0.45], waterCell: 0.025, mostWater: 30, ball: { radius: 0.04, speed: 3 },
    hint: "Плита греет до 700°: свинец на ней плавится при 327°, железо нет. Лейте жидкое железо 1700° на лёд, в воду, на доску. Тепло идёт в 10 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.13, 0.025, 0.12] }, centre: [0.16, 0.0255, 0.22], fixed: true, temperature: 873, heater: { watts: 6000, upTo: 973 } },
      ...([[0.045, 0.22, 0.01, 0.14], [0.275, 0.22, 0.01, 0.14], [0.16, 0.09, 0.105, 0.01], [0.16, 0.35, 0.105, 0.01]] as const).map(([x, z, a, b]): StiffBody => ({ stuff: rigidSteel, shape: { kind: "box", half: [a, 0.03, b] }, centre: [x, 0.0805, z], fixed: true })),
      { stuff: lead, shape: { kind: "box", half: [0.035, 0.035, 0.035] }, centre: [0.12, 0.09, 0.2] },
      { stuff: iron, shape: { kind: "box", half: [0.02, 0.02, 0.02] }, centre: [0.21, 0.075, 0.27] },
      { stuff: ice, shape: { kind: "box", half: [0.08, 0.06, 0.1] }, centre: [0.46, 0.0605, 0.22], temperature: 263 },
      { stuff: wood, shape: { kind: "box", half: [0.09, 0.02, 0.1] }, centre: [0.75, 0.0205, 0.22] },
    ],
    pools: [],
    tools: [{ title: "Лить железо 1700°", jet: { stuff: iron, temperature: 1973, radius: 0.01, speed: 1 } }, { title: "Лить свинец 400°", jet: { stuff: lead, temperature: 673, radius: 0.01, speed: 1 } }, rain, breeze],
  },
  lava: {
    kind: "stiff", title: "Лавовая лампа", planets: [earth], heatPace: 2, vessel: [0.15, 0.5, 0.15], waterCell: 0.0125, mostWater: 30,
    hint: "На дне горячая плитка 100°. Воск от тепла расширяется сильнее воды, становится легче и всплывает, наверху остывает и тонет. Лампа уже прогрета: с холода она, как и настоящая, грелась бы около часа.",
    bodies: [{ stuff: rigidSteel, shape: { kind: "box", half: [0.05, 0.00625, 0.05] }, centre: [0.075, 0.00625, 0.075], fixed: true, temperature: 372, heater: { watts: 400, upTo: 372 } }],
    pools: [{ stuff: wax, centre: [0.075, 0.0375, 0.075], half: [0.075, 0.0375, 0.075], temperature: 341 }, { centre: [0.075, 0.2375, 0.075], half: [0.075, 0.1625, 0.075], temperature: 328 }],
    tools: [pool("Вода 20°", 293), breeze],
  },
  camp: {
    kind: "flow", title: "Костёр (новое)", planets: [earth], heatPace: 4, vessel: [0.4, 0.6, 0.4], cell: 0.0125, ball: { radius: 0.03, speed: 3 },
    hint: "Новое ядро. Одной горелкой толстые поленья не разжечь, как и в жизни: плесните спирта и поднесите огонь к луже. От жара сосна распадается на уголь и газ, газ горит пламенем, уголь тлеет там, куда доходит воздух, и оставляет золу. Залейте водой. Тепло идёт в 4 раза быстрее, чем в жизни.",
    bodies: Array.from({ length: 5 }, (_, layer) => [-1, 0, 1].map((k): StiffBody => {
      const y = 0.0155 + layer * 0.0305, off = k * 0.07;
      return { stuff: wood, shape: { kind: "box", half: layer % 2 ? [0.1, 0.015, 0.015] : [0.015, 0.015, 0.1] }, centre: layer % 2 ? [0.2, y, 0.2 + off] : [0.2 + off, y, 0.2] };
    })).flat(),
    tools: [torch, { title: "Лить спирт", jet: { stuff: spirit, temperature: 293, radius: 0.012, speed: 1 } }, rain, iceBall_],
  },
  smelt: {
    kind: "flow", title: "Плавка (новое)", planets: [earth], heatPace: 10, vessel: [0.6, 0.345, 0.3], cell: 0.015, ball: { radius: 0.03, speed: 3 },
    hint: "Новое ядро. Плита греет до 700°: свинец на ней плавится при 327°, железо нет. Тепло идёт в 10 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.12, 0.0225, 0.12] }, centre: [0.15, 0.0225, 0.15], fixed: true, temperature: 873, heater: { watts: 6000, upTo: 973 } },
      ...([[0.0375, 0.15, 0.0075, 0.12], [0.2625, 0.15, 0.0075, 0.12], [0.15, 0.0375, 0.105, 0.0075], [0.15, 0.2625, 0.105, 0.0075]] as const).map(([x, z, a, b]): StiffBody => ({ stuff: rigidSteel, shape: { kind: "box", half: [a, 0.03, b] }, centre: [x, 0.075, z], fixed: true, temperature: 600 })),
      { stuff: lead, shape: { kind: "box", half: [0.03, 0.03, 0.03] }, centre: [0.11, 0.0755, 0.13] },
      { stuff: iron, shape: { kind: "box", half: [0.0225, 0.0225, 0.0225] }, centre: [0.2, 0.068, 0.19] },
      { stuff: ice, shape: { kind: "box", half: [0.075, 0.045, 0.075] }, centre: [0.45, 0.0455, 0.15], temperature: 263 },
    ],
    tools: [{ title: "Лить железо 1700°", jet: { stuff: iron, temperature: 1973, radius: 0.01, speed: 1 } }, { title: "Лить свинец 400°", jet: { stuff: lead, temperature: 673, radius: 0.01, speed: 1 } }, rain],
  },
  kettle: {
    kind: "flow", title: "Кипение (новое)", planets: [earth], heatPace: 1, vessel: [0.2, 0.3, 0.2], cell: 0.0125, ball: { radius: 0.025, speed: 2 },
    hint: "Новое ядро. Вода почти 100° на плите в 2500 Вт, время и тепло как в жизни. Пузыри растут на дне, где вода горячее 100°, и всплывают; над водой пар остывает в туман. Бросьте железо 1100°.",
    bodies: [{ stuff: rigidSteel, shape: { kind: "box", half: [0.1, 0.0125, 0.1] }, centre: [0.1, 0.0125, 0.1], fixed: true, temperature: 380, heater: { watts: 2500, upTo: 430 } }],
    pools: [{ centre: [0.1, 0.075, 0.1], half: [0.1, 0.05, 0.1], temperature: 373.1 }],
    tools: [{ title: "Железо 1100°", ball: { stuff: iron, radius: 0.025, speed: 2, temperature: 1373 } }, iceBall_, rain],
  },
  distil: {
    kind: "flow", title: "Перегонка (новое)", planets: [earth], heatPace: 1, vessel: [0.3, 0.35, 0.2], cell: 0.0125, ball: { radius: 0.025, speed: 2 },
    hint: "Новое ядро. На плите 110° горячее масло, на нём спирт. Спирт кипит при 78° и уходит паром, масло остаётся. Поднесите горелку: пар загорится. Время и тепло как в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.15, 0.0125, 0.1] }, centre: [0.15, 0.0125, 0.1], fixed: true, temperature: 385, heater: { watts: 1500, upTo: 385 } },
      { stuff: rigidSteel, shape: { kind: "ball", radius: 0.035 }, centre: [0.15, 0.22, 0.1], fixed: true, temperature: 235 },
    ],
    pools: [{ stuff: oil, centre: [0.15, 0.04, 0.1], half: [0.15, 0.015, 0.1], temperature: 366 }, { stuff: spirit, centre: [0.15, 0.07, 0.1], half: [0.15, 0.015, 0.1], temperature: 350 }],
    tools: [torch, { title: "Лить спирт", jet: { stuff: spirit, temperature: 293, radius: 0.012, speed: 1.2 } }, rain],
  },
  rime: {
    kind: "flow", title: "Наледь (новое)", planets: [earth], heatPace: 10, vessel: [0.4, 0.35, 0.3], cell: 0.0125, ball: { radius: 0.03, speed: 3 },
    hint: "Новое ядро. Стальная плита −170°. Лейте на неё воду: она застывает там, где легла, и примерзает. Тепло идёт в 10 раз быстрее, чем в жизни.",
    bodies: [{ stuff: rigidSteel, shape: { kind: "box", half: [0.1, 0.0375, 0.1] }, centre: [0.2, 0.0375, 0.15], fixed: true, temperature: 103 }],
    tools: [rain, { title: "Кипяток 99°", jet: { temperature: 372, radius: 0.012, speed: 1.2 } }, { title: "Лить свинец 400°", jet: { stuff: lead, temperature: 673, radius: 0.01, speed: 1 } }],
  },
  wax: {
    kind: "flow", title: "Воск (новое)", planets: [earth], heatPace: 30, vessel: [0.15, 0.495, 0.15], cell: 0.015,
    hint: "Новое ядро. Снизу стальной нагреватель на 150 Вт, держит 100°. Воск греется, расширяется сильнее воды и всплывает, наверху остывает и тонет. Попробуйте «Вода 20°» и «Вода 80°». Тепло идёт в 30 раз быстрее, чем в жизни.",
    bodies: [{ stuff: rigidSteel, shape: { kind: "box", half: [0.075, 0.0075, 0.075] }, centre: [0.075, 0.0075, 0.075], fixed: true, temperature: 373, heater: { watts: 150, upTo: 373 } }],
    fills: [{ what: paraffin, from: [0, 0.015, 0], to: [0.15, 0.09, 0.15], temperature: 336 }, { what: water, from: [0, 0.09, 0], to: [0.15, 0.405, 0.15], temperature: 328 }],
    tools: [{ title: "Вода 20°", bath: 293 }, { title: "Вода 80°", bath: 353 }],
  },
  calm: {
    kind: "flow", title: "Вода (новое)", planets: [earth], heatPace: 1, vessel: [0.4, 0.3, 0.2], cell: 0.0125, bodies: [],
    hint: "Новое ядро. Спокойная вода 20°: ничего не греет и не толкает, верх должен быть ровным. Коснитесь: упадёт стальной шар, а с кнопкой – ледяной.",
    fills: [{ what: water, from: [0, 0, 0], to: [0.4, 0.1, 0.2], temperature: 293 }],
    ball: { radius: 0.035, speed: 2 }, tools: [iceBall_, rain],
  },
  still: {
    kind: "stiff", title: "Перегонка", planets: [earth], heatPace: 10, vessel: [0.5, 0.55, 0.36], waterCell: 0.02, mostWater: 30,
    hint: "На горячей плите масло, на нём спирт. Спирт кипит при 78° и уходит паром, масло остаётся. Пар садится на холодный шар и на стекло и стекает обратно. Поднесите горелку: пар загорится. При лампе видно лучше. Тепло идёт в 10 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.25, 0.01, 0.18] }, centre: [0.25, 0.01, 0.18], fixed: true, temperature: 385, heater: { watts: 1500, upTo: 400 } },
      { stuff: rigidSteel, shape: { kind: "ball", radius: 0.07 }, centre: [0.25, 0.32, 0.18], fixed: true, temperature: 235 },
    ],
    pools: [{ stuff: oil, centre: [0.25, 0.04, 0.18], half: [0.25, 0.02, 0.18], temperature: 350 }, { stuff: spirit, centre: [0.25, 0.08, 0.18], half: [0.25, 0.02, 0.18], temperature: 345 }],
    tools: [torch, { title: "Лить спирт", jet: { stuff: spirit, temperature: 293, radius: 0.012, speed: 1.2 } }, { title: "Лить масло 280°", jet: { stuff: oil, temperature: 553, radius: 0.012, speed: 1 } }, rain, breeze],
  },
  frost: {
    kind: "stiff", title: "Наледь", planets: [earth], heatPace: 10, vessel: [0.6, 0.5, 0.45], waterCell: 0.025, mostWater: 30, ball: { radius: 0.03, speed: 3 },
    hint: "Стальная плита −170°. Лейте на неё воду: она застывает там, где легла, и нарастает коркой, пока сталь не согреется. Тепло идёт в 10 раз быстрее, чем в жизни.",
    bodies: [{ stuff: rigidSteel, shape: { kind: "box", half: [0.13, 0.05, 0.13] }, centre: [0.3, 0.0505, 0.22], fixed: true, temperature: 103 }],
    pools: [],
    tools: [rain, { title: "Кипяток 99°", jet: { temperature: 372, radius: 0.012, speed: 1.2 } }, { title: "Лить свинец 400°", jet: { stuff: lead, temperature: 673, radius: 0.01, speed: 1 } }, breeze],
  },
  layers: {
    kind: "stiff", title: "Слои", planets: [earth], heatPace: 10, vessel: [0.5, 0.5, 0.3], waterCell: 0.025, mostWater: 60, ball: { radius: 0.035, speed: 2 },
    hint: "Масло залито под воду. Оно легче и само уйдёт наверх. Дерево плавает высоко, а лёд почти целиком погружён в масло: они почти одной плотности. Талая вода из-подо льда тонет в масле.",
    bodies: [{ stuff: wood, shape: { kind: "box", half: [0.04, 0.02, 0.03] }, centre: [0.12, 0.4, 0.15] }, { stuff: ice, shape: { kind: "box", half: [0.035, 0.025, 0.035] }, centre: [0.36, 0.4, 0.15], temperature: 268 }],
    pools: [{ stuff: oil, centre: [0.25, 0.06, 0.15], half: [0.25, 0.06, 0.15], temperature: 293 }, { centre: [0.25, 0.18, 0.15], half: [0.25, 0.06, 0.15], temperature: 293 }],
    tools: [{ title: "Лить масло", jet: { stuff: oil, temperature: 293, radius: 0.015, speed: 1 } }, rain, { title: "Лить свинец 400°", jet: { stuff: lead, temperature: 673, radius: 0.008, speed: 1 } }],
  },
  range: {
    kind: "stiff", title: "Тир", ...ground, vessel: [1.7, 0.9, 1.1], waterCell: 0.034, ball: { radius: 0.01, speed: 400 },
    hint: "Стальной шарик 20 мм, 33 г, 400 м/с. Слева направо: железо 1 мм, железо 4 мм, сосна, стекло, лёд, гранит. Меньшая скорость и ядро дают вмятины.",
    bodies: [
      { stuff: iron, shape: { kind: "sheet", half: [0.13, 0.22, 0.0005] }, centre: [0.18, 0.24, 0.62], fixed: true },
      { stuff: iron, shape: { kind: "sheet", half: [0.13, 0.22, 0.002] }, centre: [0.47, 0.24, 0.62], fixed: true },
      { stuff: wood, shape: { kind: "box", half: [0.1, 0.22, 0.02] }, centre: [0.73, 0.221, 0.62], fixed: true },
      { stuff: glass, shape: { kind: "box", half: [0.12, 0.2, 0.003] }, centre: [0.98, 0.201, 0.62], fixed: true },
      { stuff: ice, shape: { kind: "box", half: [0.1, 0.17, 0.1] }, centre: [1.24, 0.171, 0.6], temperature: 263 },
      { stuff: granite, shape: { kind: "box", half: [0.09, 0.2, 0.1] }, centre: [1.5, 0.201, 0.6] },
      { stuff: wood, shape: { kind: "box", half: [0.42, 0.25, 0.09] }, centre: [0.45, 0.251, 0.2] },
    ],
    pools: [],
    tools: [slow, heavy],
  },
  mirror: {
    kind: "stiff", title: "Зеркало", ...ground, vessel: [1.6, 1, 1.3],
    hint: "Зеркало 90 на 70 см, 6 мм стекла с серебром. Покрутите камеру, потом коснитесь его: полетит шар. Осколки тоже отражают.",
    bodies: [
      { stuff: mirror, shape: { kind: "box", half: [0.45, 0.35, 0.003] }, centre: [0.8, 0.352, 0.35] },
      { stuff: wood, shape: { kind: "box", half: [0.04, 0.3, 0.03] }, centre: [0.5, 0.3, 0.315], fixed: true },
      { stuff: wood, shape: { kind: "box", half: [0.04, 0.3, 0.03] }, centre: [1.1, 0.3, 0.315], fixed: true },
      { stuff: wood, shape: { kind: "box", half: [0.45, 0.012, 0.015] }, centre: [0.8, 0.012, 0.37], fixed: true },
      { stuff: granite, shape: { kind: "box", half: [0.09, 0.09, 0.09] }, centre: [0.45, 0.09, 0.85] },
      { stuff: wood, shape: { kind: "box", half: [0.07, 0.16, 0.07] }, centre: [1.2, 0.16, 0.8] },
      { stuff: rigidSteel, shape: { kind: "ball", radius: 0.09 }, centre: [0.85, 0.09, 0.95] },
    ],
    pools: [],
    tools: [wind],
  },
  corridor: {
    kind: "stiff", title: "Зеркала", ...ground, vessel: [1.8, 1, 1.3],
    hint: "Зеркала друг напротив друга и зеркальный шар. Каждое зеркало открывает окно в эту же сцену, а в окне открываются новые. Всё бьётся.",
    bodies: [
      { stuff: mirror, shape: { kind: "box", half: [0.004, 0.36, 0.5] }, centre: [0.12, 0.365, 0.6] },
      { stuff: mirror, shape: { kind: "box", half: [0.004, 0.36, 0.5] }, centre: [1.68, 0.365, 0.6] },
      { stuff: mirror, shape: { kind: "box", half: [0.5, 0.36, 0.004] }, centre: [0.9, 0.365, 0.1] },
      ...[0.1, 1.7].flatMap((x) => [0.2, 1].map((z): StiffBody => ({ stuff: wood, shape: { kind: "box", half: [0.015, 0.25, 0.03] }, centre: [x + (x < 1 ? -0.005 : 0.005), 0.25, z], fixed: true }))),
      ...[0.14, 1.66].map((x): StiffBody => ({ stuff: wood, shape: { kind: "box", half: [0.012, 0.01, 0.45] }, centre: [x, 0.01, 0.6], fixed: true })),
      ...[0.55, 1.25].map((x): StiffBody => ({ stuff: wood, shape: { kind: "box", half: [0.03, 0.25, 0.015] }, centre: [x, 0.25, 0.077], fixed: true })),
      { stuff: wood, shape: { kind: "box", half: [0.45, 0.01, 0.012] }, centre: [0.9, 0.01, 0.12], fixed: true },
      { stuff: mirror, shape: { kind: "ball", radius: 0.13 }, centre: [0.9, 0.13, 0.55] },
      { stuff: granite, shape: { kind: "box", half: [0.07, 0.07, 0.07] }, centre: [0.6, 0.07, 0.85] },
      { stuff: wood, shape: { kind: "box", half: [0.06, 0.14, 0.06] }, centre: [1.2, 0.14, 0.8] },
    ],
    pools: [],
    tools: [wind],
  },
  bridge: {
    kind: "stiff", title: "Мост", ...ground, vessel,
    hint: "Гранитная плита на двух опорах. Коснитесь её: треснет там, где напряжение выше прочности.",
    bodies: [
      { stuff: granite, shape: { kind: "box", half: [0.14, 0.25, 0.18] }, centre: [0.3, 0.25, 0.5] },
      { stuff: granite, shape: { kind: "box", half: [0.14, 0.25, 0.18] }, centre: [1.7, 0.25, 0.5] },
      { stuff: granite, shape: { kind: "box", half: [0.86, 0.045, 0.16] }, centre: [1, 0.546, 0.5] },
    ],
    pools: [],
  },
  sand: {
    kind: "stiff", title: "Песок", ...ground, vessel: [1.29, 0.9, 1.11], waterCell: 0.03, mostWater: 120, ball: { radius: 0.1, speed: 11 },
    hint: "Куча лежит под углом, который держит трение. Пока она в покое, это одно тело; зёрнами становится только то, что летит. Бросьте шар, полейте водой: мокрый песок держит стенку, залитый плывёт.",
    bodies: [{ stuff: sand, shape: { kind: "heap" }, centre: [0.65, 0.25, 0.55] }],
    pools: [],
    tools: [rain, cold, wind],
  },
  ice: {
    kind: "stiff", title: "Лёд", planets: [earth], heatPace: 20, vessel: [0.99, 0.69, 0.81], ball: { radius: 0.08, speed: 10 }, waterCell: 0.03, mostWater: 130,
    hint: "Ледяная плита, −30°. Включите струю и коснитесь льда: она прорежет дырку. Налитая вода примерзает. Тепло идёт в 20 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: granite, shape: { kind: "box", half: [0.07, 0.1, 0.25] }, centre: [0.18, 0.1, 0.4], temperature: 273, fixed: true },
      { stuff: granite, shape: { kind: "box", half: [0.07, 0.1, 0.25] }, centre: [0.82, 0.1, 0.4], temperature: 273, fixed: true },
      { stuff: ice, shape: { kind: "box", half: [0.34, 0.055, 0.24] }, centre: [0.5, 0.255, 0.4], temperature: 243 },
    ],
    pools: [],
    tools: [needle, cold, freeze, frost, thaw, wind],
  },
  melt: {
    kind: "stiff", title: "Таяние", planets: [earth], heatPace: 20, vessel: [0.9, 0.7, 0.8], ball: { radius: 0.08, speed: 10 }, waterCell: 0.025,
    hint: "Лёд, 25 кг, на стальной плите в 200°. Тепло идёт в 20 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: rigidSteel, shape: { kind: "box", half: [0.33, 0.05, 0.28] }, centre: [0.45, 0.05, 0.4], temperature: 473, fixed: true },
      { stuff: ice, shape: { kind: "box", half: [0.15, 0.15, 0.15] }, centre: [0.45, 0.255, 0.4], temperature: 263 },
    ],
    pools: [],
  },
  water: {
    kind: "stiff", title: "Вода", planets: [earth], heatPace: 60, vessel: [1.008, 0.684, 0.612], waterCell: 0.036, mostWater: 260,
    hint: "Лёд, сосна и гранит в воде 20°. Лёд тает; заморозьте воду и лейте на лёд. Тепло идёт в 60 раз быстрее, чем в жизни.",
    bodies: [
      { stuff: ice, shape: { kind: "box", half: [0.1, 0.08, 0.1] }, centre: [0.2, 0.42, 0.3], temperature: 263 },
      { stuff: wood, shape: { kind: "box", half: [0.14, 0.05, 0.08] }, centre: [0.52, 0.45, 0.3] },
      { stuff: granite, shape: { kind: "box", half: [0.08, 0.08, 0.08] }, centre: [0.84, 0.45, 0.3] },
    ],
    pools: [{ centre: [0.504, 0.153, 0.306], half: [0.504, 0.153, 0.306], temperature: 293 }],
    tools: [freeze, cold, needle, wind, frost, thaw],
  },
  pool: {
    kind: "stiff", title: "Бассейн", planets: [earth], heatPace: 30, vessel: [0.9, 0.756, 0.72], waterCell: 0.036, mostWater: 220,
    hint: "Выберите воду и шар, потом коснитесь бассейна. Раскалённый шар сначала окутан паром и остывает медленно, потом вода касается его и вскипает. Тепло идёт в 30 раз быстрее, чем в жизни.",
    bodies: [],
    pools: [{ centre: [0.45, 0.144, 0.36], half: [0.45, 0.144, 0.36], temperature: 293 }],
    tools: [pool("Вода 20°", 293), pool("Ледяная 0°", 273.2), pool("Кипяток 99°", 372), rain, iceBall, hotBall, freeze, frost],
  },
  dew: {
    kind: "stiff", title: "Роса", planets: [earth], heatPace: 30, vessel: [0.9, 0.6, 0.5], waterCell: 0.036, mostWater: 40,
    hint: "Слева сталь −60°, потом сталь 2°, сосна 20° и лёд −25°. Влага садится из воздуха комнаты: росой или инеем. С кипятком пара больше. Тепло идёт в 30 раз быстрее, чем в жизни.",
    bodies: [0, 1, 2, 3].flatMap((i): StiffBody[] => {
      const x = 0.15 + i * 0.2, y = 0.2;
      return [
        { stuff: granite, shape: { kind: "box", half: [0.06, 0.07, 0.06] }, centre: [x, 0.07, 0.25] },
        i === 0 ? { stuff: rigidSteel, shape: { kind: "ball", radius: 0.055 }, centre: [x, y - 0.004, 0.25], temperature: 213 }
          : i === 1 ? { stuff: rigidSteel, shape: { kind: "box", half: [0.05, 0.05, 0.05] }, centre: [x, y - 0.009, 0.25], temperature: 275 }
          : i === 2 ? { stuff: wood, shape: { kind: "box", half: [0.05, 0.05, 0.05] }, centre: [x, y - 0.009, 0.25] }
          : { stuff: ice, shape: { kind: "box", half: [0.05, 0.05, 0.05] }, centre: [x, y - 0.009, 0.25], temperature: 248 },
      ];
    }),
    pools: [{ centre: [0.45, 0.025, 0.25], half: [0.45, 0.025, 0.25], temperature: 293 }],
    tools: [pool("Вода 20°", 293), pool("Кипяток 99°", 372), rain, hotBall],
  },
  // Down is wherever the mass is. Around it: a ring of balls on circular orbits, v = sqrt(GM / r), and matter at rest that falls.
  space: {
    kind: "stiff", title: "Космос", planets: [{ centre: [1, 0.8, 0.8], pull: 0.12 }], heatPace: 1, vessel: [2, 1.6, 1.6], space: true, attraction: 1.35e-3,
    hint: "Ни пола, ни воздуха. Всё притягивает всё: одно облако песка падает на планету, другое на орбите стягивается в луну. Притяжение усилено в 20 миллионов раз, чтобы не ждать годами.",
    bodies: [
      { stuff: granite, shape: { kind: "ball", radius: 0.2 }, centre: [1, 0.8, 0.8], fixed: true },
      ...Array.from({ length: 12 }, (_, i): StiffBody => {
        const a = (i / 12) * Math.PI * 2, r = 0.4 + 0.05 * (i % 3), v = Math.sqrt(0.12 / r);
        return { stuff: rigidSteel, shape: { kind: "ball", radius: 0.022 }, centre: [1 + r * Math.cos(a), 0.8, 0.8 + r * Math.sin(a)], velocity: [-v * Math.sin(a), 0, v * Math.cos(a)] };
      }),
      { stuff: sand, shape: { kind: "grains", half: [0.18, 0.18, 0.18], radius: 0.011, apart: 1.5 }, centre: [1, 1.4, 0.8] },
      { stuff: sand, shape: { kind: "grains", half: [0.16, 0.16, 0.16], radius: 0.011, apart: 1.25 }, centre: [1, -0.05, 0.8], velocity: [0.4, 0, 0] },
      { stuff: ice, shape: { kind: "box", half: [0.06, 0.04, 0.05] }, centre: [0.62, 1.1, 0.8] },
      { stuff: granite, shape: { kind: "box", half: [0.05, 0.05, 0.05] }, centre: [1.4, 1.1, 0.9] },
      { stuff: wood, shape: { kind: "box", half: [0.09, 0.02, 0.03] }, centre: [1.3, 0.45, 0.6] },
    ],
    pools: [],
  },
  // Charpy's test: the same bars, supports and blows, only temperature differs.
  temper: {
    kind: "stiff", title: "Одна сталь", ...ground, vessel: [2, 1, 1.2],
    hint: "Одно и то же железо, шар 33 кг, 8 м/с. Слева −196°: лопается. Посередине 20°: гнётся. Справа 1200°: складывается. Прочность настоящая.",
    bodies: [77, 293, 1473].flatMap((temperature, i): StiffBody[] => {
      const x = 0.4 + i * 0.6;
      return [
        { stuff: rigidSteel, shape: { kind: "box", half: [0.1, 0.17, 0.06] }, centre: [x, 0.17, 0.2], fixed: true },
        { stuff: rigidSteel, shape: { kind: "box", half: [0.1, 0.17, 0.06] }, centre: [x, 0.17, 1], fixed: true },
        { stuff: iron, shape: { kind: "rod", half: [0.035, 0.02, 0.47] }, centre: [x, 0.3605, 0.6], temperature },
        { stuff: rigidSteel, shape: { kind: "ball", radius: 0.1 }, centre: [x, 0.8, 0.6], velocity: [0, -7.5, 0] },
      ];
    }),
    pools: [],
  },
  rope: {
    kind: "rope", title: "Верёвка", ...ground, vessel: [2, 1.4, 1],
    hint: "Тяните концы. Форма покоя находится сразу, из одного уравнения, без ожидания, пока верёвка докачается.",
    from: [0.25, 0.95, 0.5], to: [1.75, 1.15, 0.5], length: 1.9, line: 0.25,
    small: { centre: [1, -0.2, 0.5], pull: 20, radius: 0.55 },
  },
  rubber: {
    kind: "stiff", title: "Резина", ...ground, vessel: [1.5, 1.2, 0.9],
    hint: "Мягкая резина в одном мире со сталью и деревом. Коснитесь: полетит шар, 33 кг.",
    bodies: [
      { stuff: rubber, shape: { kind: "softBox", half: [0.15, 0.3, 0.15], spacing: 0.06 }, centre: [0.4, 0.3, 0.45] },
      { stuff: rubber, shape: { kind: "softBall", radius: 0.18, spacing: 0.052 }, centre: [1.05, 0.75, 0.45] },
      { stuff: wood, shape: { kind: "box", half: [0.13, 0.025, 0.1] }, centre: [0.4, 0.64, 0.45] },
      { stuff: rigidSteel, shape: { kind: "box", half: [0.05, 0.05, 0.05] }, centre: [0.4, 0.73, 0.45] },
    ],
    pools: [],
  },
} as const satisfies Record<string, Scene>;

export type SceneId = keyof typeof scenes;
