/** Зёрна: размер вдоль трёх осей тела, м (у волокон одна сторона длинная), насколько одно светлее другого и из чего они: какая доля и какого цвета. */
export interface Grain { size: [number, number, number]; varies: number; parts: { share: number; tint: [number, number, number] }[] }
/** Цвет издалека, когда зёрен не разглядеть. */
const blend = (g: Grain) => [0, 1, 2].map(c => g.parts.reduce((s, p) => s + p.share * p.tint[c]!, 0)) as [number, number, number];

/** Как твёрдое держит удар. stiff – жёсткость (Юнг), Па; thins – во сколько тоньше становится, когда тянут (Пуассон); tears – прочность на разрыв, Па;
 * dents – твёрдость, Па: сильнее в одном месте не нажать; cracks – работа трещины, Дж/м²; tires – показатель усталости: время до излома падает как нагрузка в этой степени, поэтому короткий удар держит лучше. */
export interface Firm { stiff: number; thins: number; tears: number; dents: number; cracks: number; tires: number }
/** Работа трещины из вязкости разрушения K, Па·√м (Irwin). */
const cracksOf = (tough: number, stiff: number, thins: number) => tough ** 2 * (1 - thins ** 2) / stiff;

/** Паспорт вещества: только числа. Кривые, фазы и давление пара из них считаются. Температуры в кельвинах, остальное в СИ. */
export interface Substance {
  name: string; density: number; molar: number;
  /** Плотность твёрдого у точки плавления, кг/м³. */
  packs: number;
  melts: number; boils: number; fusion: number; vaporization: number;
  heatSolid: number; heatLiquid: number; heatGas: number; /** Теплопроводность твёрдого, жидкого и газа, Вт/(м·К). */
  conductsSolid: number; conducts: number; conductsGas: number; swells: number;
  /** Натяжение у точки кипения, Н/м, и угол смачивания стенки, градусы. */
  tension: number; wets: number;
  /** Вязкость у точки кипения, Па·с, и энергия запуска, Дж/моль: по ней вязкость при любой температуре. */
  viscosity: number; loosens: number;
  /** Преломление жидкого и сколько красного, зелёного и синего гасит метр, 1/м. У металла – миллионы: свет не проходит. */
  bends: number; absorbs: [number, number, number];
  /** Мутность твёрдого: какую часть света рассеивает метр, 1/м. От пузырьков 1,5 · доля / радиус (docs/core-crack.md); пойдёт от скорости замерзания, когда воздух войдёт в книгу. */
  hazes: number;
  /** Цвет: какую долю красного, зелёного и синего отражает сама поверхность (у металла) или мутная толща. */
  tint: [number, number, number];
  /** Рисунок твёрдого: из каких зёрен оно сложено. Не задан – одноцветное. */
  grain?: Grain;
  /** Трение твёрдого о такое же, доля от нажима. */
  grips: number;
  /** Прочность твёрдого. Не задана – тел из него пока не делаем. */
  firm?: Firm;
  /** Летучесть: множитель к давлению пара. Не задана – как в природе, 0 – не испаряется совсем (таких нет, но для опыта удобно). */
  volatile?: number;
  /** Сколько его в обычном комнатном воздухе, доля молекул. Не задано – нет. */
  aired?: number;
}

/** Сколько места занимает килограмм при температуре t, м³. То же, что takes в laws/matter.wgsl. */
export const spanOf = (m: Substance, t: number) => t < m.melts ? 1 / m.packs : (1 + m.swells * (t - m.melts)) / m.density;

// Лёд: жёсткость 9,1 ГПа, прочность 1 МПа, K 0,12 МПа·√м (engineeringtoolbox; у Petrovic, 2003, разброс 0,7–3,1 МПа и 0,05–0,15). Твёрдость – по памяти. Усталость – из 1,6 МПа при ударе в доли миллисекунды (Lange и Ahrens, 1983).
const ICY: Firm = { stiff: 9.1e9, thins: 0.33, tears: 1e6, dents: 1e7, cracks: cracksOf(1.2e5, 9.1e9, 0.33), tires: 21 };
// Обычное стекло: 72 ГПа, 0,23, 41 МПа (Pilkington ATS-129), K 0,75 МПа·√м, Кнуп 570 (makeitfrom.com). Усталость 18 в воздухе при влажности 50 % (патент US 11156594).
const GLASSY: Firm = { stiff: 7.2e10, thins: 0.23, tears: 4.1e7, dents: 5.6e9, cracks: cracksOf(7.5e5, 7.2e10, 0.23), tires: 18 };
// Гранит: 47,6 ГПа, 0,25, на изгиб 15,2 МПа – средние по десяткам гранитов (hal-01743870). Вязкость K 1,7 МПа·√м, твёрдость и усталость – по памяти.
const STONY: Firm = { stiff: 4.76e10, thins: 0.25, tears: 1.52e7, dents: 3e9, cracks: cracksOf(1.7e6, 4.76e10, 0.25), tires: 40 };
// Простая сталь S235: на разрыв от 360 МПа, HB 100–154 (fractory.com). Работа трещины 251 кДж/м² измерена у близкой S355 при 20 °C (Dzioba и Lipiec, 2019, PMC6926706). Усталость – порядок величины: на короткий удар сталь крепче на десятую.
const STEELY: Firm = { stiff: 2e11, thins: 0.3, tears: 3.6e8, dents: 1.25e9, cracks: 2.5e5, tires: 100 };
/** Сосна. Настоящая вдоль волокон в десятки раз прочнее, чем поперёк; здесь она всюду такая, как вдоль. Жёсткость, изгиб и твёрдость – порядок из Wood Handbook, работа излома поперёк волокон около 10 кДж/м², прочность падает на 7–8 % за каждое удесятерение времени (Madison). Всё по памяти. */
const WOODY: Firm = { stiff: 1e10, thins: 0.35, tears: 8.5e7, dents: 2.5e7, cracks: 1e4, tires: 31 };

// Справочные значения (CRC Handbook), по памяти. Трение твёрдых спирта, ртути и воздуха не измерено – оценка. Последнее вещество выдумано: в природе такого нет.
export const SUBSTANCES: Substance[] = [
  { name: "Вода", aired: 0.012, /* влажность около 50 % при 20 °C */ density: 998, packs: 917, molar: 0.018015, grips: 0.05, firm: ICY, melts: 273.15, boils: 373.15, fusion: 334e3, vaporization: 2257e3, heatSolid: 2100, heatLiquid: 4186, heatGas: 2030, conductsSolid: 2.2, conducts: 0.6, conductsGas: 0.025, swells: 4e-4, tension: 0.059, wets: 50, viscosity: 2.8e-4, loosens: 15700, bends: 1.33, absorbs: [0.29, 0.06, 0.012], hazes: 0, /* медленнее 1,5 мкм/с лёд растёт без пузырьков (Bari и Hallett, 1974) */ tint: [0.86, 0.93, 0.97] },
  { name: "Спирт", density: 789, packs: 870, molar: 0.04607, grips: 0.1, melts: 159, boils: 351.4, fusion: 108e3, vaporization: 846e3, heatSolid: 970, heatLiquid: 2440, heatGas: 1430, conductsSolid: 0.2, conducts: 0.17, conductsGas: 0.02, swells: 1.1e-3, tension: 0.0177, wets: 15, viscosity: 4.3e-4, loosens: 14000, bends: 1.36, absorbs: [0.25, 0.05, 0.02], hazes: 0, tint: [0.9, 0.93, 0.95] },
  { name: "Ртуть", density: 13534, packs: 14190, molar: 0.20059, grips: 0.3, melts: 234.3, boils: 629.9, fusion: 11.4e3, vaporization: 294.7e3, heatSolid: 140, heatLiquid: 139, heatGas: 104, conductsSolid: 28, conducts: 8.5, conductsGas: 0.01, swells: 1.8e-4, tension: 0.39, wets: 130, viscosity: 9e-4, loosens: 2500, bends: 1.7, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: [0.78, 0.77, 0.78] },
  { name: "Свинец", density: 10660, packs: 11005, molar: 0.2072, grips: 0.9, melts: 600.6, boils: 2022, fusion: 23e3, vaporization: 866e3, heatSolid: 138, heatLiquid: 147, heatGas: 100, conductsSolid: 31, conducts: 16, conductsGas: 0.02, swells: 1.2e-4, tension: 0.45, wets: 130, viscosity: 7.8e-4, loosens: 8600, bends: 2, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: [0.62, 0.64, 0.69] },
  { name: "Выдуманное", density: 2500, packs: 2300, molar: 0.09, grips: 0.3, melts: 310, boils: 420, fusion: 60e3, vaporization: 400e3, heatSolid: 900, heatLiquid: 1500, heatGas: 800, conductsSolid: 3, conducts: 2, conductsGas: 0.02, swells: 8e-4, tension: 0.04, wets: 40, viscosity: 1e-3, loosens: 12000, bends: 1.4, absorbs: [0.8, 5, 1.8], hazes: 20, tint: [0.85, 0.55, 0.75] },
];
export const WATER = SUBSTANCES[0]!, LEAD = SUBSTANCES[3]!;
/** Вода с каплей синего красителя, как в опытах со стеклом: иначе в заполненном ходе её не видно. От воды отличается только тем, сколько гасит света. */
export const DYED: Substance = { ...WATER, absorbs: [7, 1.6, 0.6] };
/** Густые. Вязкость при 20 °C: масло 0,065, глицерин 1,41 Па·с, энергия запуска – по двум точкам, 20 и 60 °C, по памяти. Мёд измерен: 7,43 Па·с и 68,7 кДж/моль (docs/library.md); от сорта и влаги он бывает от 2 до 100. Остальное – по памяти.
 * Закон вязкости от тепла верен между комнатой и 60 °C; у точки кипения это число для счёта, а не измеренное. Мёд не кипит, а разлагается: кипящая в нём вода пока не отдельно, поэтому он не испаряется совсем. */
export const OIL: Substance = { name: "Масло", density: 935, packs: 960, molar: 0.88, grips: 0.1, melts: 256, boils: 620, fusion: 150e3, vaporization: 200e3, heatSolid: 1800, heatLiquid: 1970, heatGas: 2000, conductsSolid: 0.2, conducts: 0.17, conductsGas: 0.02, swells: 7.2e-4, tension: 0.033, wets: 20, viscosity: 1.4e-4, loosens: 28500, bends: 1.474, absorbs: [1.5, 4, 60], hazes: 300, tint: [0.95, 0.9, 0.6], volatile: 0 };
export const GLYCERIN: Substance = { name: "Глицерин", density: 1261, packs: 1300, molar: 0.0921, grips: 0.1, melts: 291, boils: 563, fusion: 199e3, vaporization: 970e3, heatSolid: 1500, heatLiquid: 2430, heatGas: 1700, conductsSolid: 0.3, conducts: 0.285, conductsGas: 0.02, swells: 5e-4, tension: 0.063, wets: 20, viscosity: 1.59e-5, loosens: 58000, bends: 1.473, absorbs: [0.6, 0.3, 0.3], hazes: 300, tint: [0.95, 0.95, 0.95] };
export const HONEY: Substance = { name: "Мёд", density: 1420, packs: 1450, molar: 0.18, grips: 0.1, melts: 230, boils: 420, fusion: 100e3, vaporization: 1000e3, heatSolid: 1500, heatLiquid: 2300, heatGas: 1700, conductsSolid: 0.4, conducts: 0.35, conductsGas: 0.02, swells: 4e-4, tension: 0.055, wets: 30, viscosity: 1.49e-3, loosens: 68700, bends: 1.49, absorbs: [2.5, 16, 110], hazes: 300, tint: [0.95, 0.7, 0.3], volatile: 0 };
// Из чего сосуды. Тот же паспорт: стенка отличается от воды только числами. У стекла нет точки плавления, 1000 К – размягчение.
export const GLASS: Substance = { name: "Стекло", density: 2500, packs: 2500, molar: 0.0601, grips: 0.9, firm: GLASSY, melts: 1000, boils: 2500, fusion: 1e5, vaporization: 1e7, heatSolid: 840, heatLiquid: 1300, heatGas: 800, conductsSolid: 1, conducts: 1, conductsGas: 0.02, swells: 2.7e-5, tension: 0.3, wets: 0, viscosity: 1, loosens: 3e5, bends: 1.52, absorbs: [1.7, 0.45, 0.9], hazes: 0, tint: [0.9, 0.95, 0.93] };
// Воздух – сухая смесь азота и кислорода как одно вещество. Когда дойдём до горения, разделится на два.
export const AIR: Substance = { name: "Воздух", aired: 0.988, density: 870, packs: 1000, molar: 0.02896, grips: 0.1, melts: 60, boils: 78.8, fusion: 25.7e3, vaporization: 199e3, heatSolid: 1000, heatLiquid: 2000, heatGas: 1005, conductsSolid: 0.2, conducts: 0.14, conductsGas: 0.026, swells: 3e-3, tension: 0.009, wets: 0, viscosity: 1.7e-4, loosens: 1500, bends: 1.0003, absorbs: [0, 0, 0], hazes: 8, tint: [1, 1, 1] };
export const ALUMINIUM: Substance = { name: "Алюминий", density: 2700, packs: 2700, molar: 0.02698, grips: 1.0, melts: 933.5, boils: 2743, fusion: 397e3, vaporization: 10.9e6, heatSolid: 900, heatLiquid: 1180, heatGas: 770, conductsSolid: 237, conducts: 90, conductsGas: 0.02, swells: 6.9e-5, tension: 0.86, wets: 0, viscosity: 6e-4, loosens: 16500, bends: 1.1, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: [0.91, 0.92, 0.92] };
// Твёрдое для сцен. Числа справочные, по памяти.
/** Следы проката: тонкие полосы вдоль, одна чуть светлее другой. */
const ROLLED: Grain = { size: [0.002, 0.4, 0.002], varies: 0.16, parts: [{ share: 1, tint: [0.56, 0.57, 0.58] }] };
export const STEEL: Substance = { name: "Сталь", density: 7000, packs: 7800, molar: 0.05585, grips: 0.6, firm: STEELY, melts: 1750, boils: 3134, fusion: 250e3, vaporization: 6.1e6, heatSolid: 490, heatLiquid: 820, heatGas: 450, conductsSolid: 45, conducts: 35, conductsGas: 0.02, swells: 1.2e-4, tension: 1.2, wets: 130, viscosity: 1e-3, loosens: 41000, bends: 2, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: blend(ROLLED), grain: ROLLED };
/** Полевой шпат, кварц и слюда. */
const MINERALS: Grain = { size: [0.006, 0.006, 0.006], varies: 0.2, parts: [{ share: 0.62, tint: [0.62, 0.47, 0.40] }, { share: 0.29, tint: [0.52, 0.51, 0.50] }, { share: 0.09, tint: [0.06, 0.06, 0.07] }] };
export const GRANITE: Substance = { name: "Гранит", density: 2450, packs: 2650, molar: 0.065, grips: 0.7, firm: STONY, melts: 1500, boils: 3500, fusion: 3e5, vaporization: 1e7, heatSolid: 790, heatLiquid: 1400, heatGas: 800, conductsSolid: 2.8, conducts: 1.5, conductsGas: 0.02, swells: 6e-5, tension: 0.3, wets: 0, viscosity: 1, loosens: 2e5, bends: 1.54, absorbs: [1e5, 1e5, 1e5], hazes: 0, tint: blend(MINERALS), grain: MINERALS };
/** Сшитая резина с сажей. Не плавится, а разлагается: 500 К – предел, дальше это уже другое вещество. По памяти. */
export const RUBBER: Substance = { name: "Резина", density: 970, packs: 970, molar: 0.068, grips: 0.8, melts: 500, boils: 900, fusion: 1e5, vaporization: 1e6, heatSolid: 1900, heatLiquid: 2000, heatGas: 1500, conductsSolid: 0.16, conducts: 0.16, conductsGas: 0.02, swells: 6.6e-4, tension: 0.03, wets: 90, viscosity: 1e3, loosens: 50000, bends: 1.52, absorbs: [1e5, 1e5, 1e5], hazes: 0, tint: [0.42, 0.05, 0.05] };
/** Светлая весенняя древесина и тёмная летняя, волокна вдоль доски. */
const FIBRES: Grain = { size: [0.25, 0.007, 0.007], varies: 0.15, parts: [{ share: 0.7, tint: [0.68, 0.49, 0.29] }, { share: 0.3, tint: [0.46, 0.29, 0.14] }] };
/** Сосна не плавится: в жизни она раньше обуглится. Пока горения нет, точка плавления стоит заведомо выше всего, что здесь бывает. */
export const PINE: Substance = { name: "Сосна", density: 500, packs: 500, molar: 0.162, grips: 0.4, firm: WOODY, melts: 3000, boils: 4000, fusion: 1e5, vaporization: 1e6, heatSolid: 1600, heatLiquid: 1600, heatGas: 1600, conductsSolid: 0.13, conducts: 0.13, conductsGas: 0.02, swells: 0, tension: 0.03, wets: 40, viscosity: 1, loosens: 2e5, bends: 1.5, absorbs: [1e4, 1e4, 1e4], hazes: 0, tint: blend(FIBRES), grain: FIBRES };
