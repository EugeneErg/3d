/** Зёрна: размер вдоль трёх осей тела, м (у волокон одна сторона длинная), насколько одно светлее другого и из чего они: какая доля и какого цвета. */
export interface Grain { size: [number, number, number]; varies: number; parts: { share: number; tint: [number, number, number] }[] }
/** Цвет издалека, когда зёрен не разглядеть. */
const blend = (g: Grain) => [0, 1, 2].map(c => g.parts.reduce((s, p) => s + p.share * p.tint[c]!, 0)) as [number, number, number];

/** Крупинки в воздухе: поперечник, м; плотность самой крупинки, кг/м³; какую долю погашенного света они рассеивают, а не съедают, по цветам; насколько шлют его вперёд (0 – во все стороны, 1 – прямо). stops – сколько гасит килограмм, м²: измеренное, для тех, что мельче волны света; у крупных это следует из размера. */
export interface Floats { speck: number; grit: number; glints: [number, number, number]; ahead: number; stops?: number; /** Из каких шариков сложена крупинка, м; не сказано – она сама и есть шарик. */ bead?: number }

/** Паспорт вещества: только числа. Кривые, фазы и давление пара из них считаются. Температуры в кельвинах, остальное в СИ. */
export interface Substance {
  name: string; density: number; molar: number;
  /** Плотность твёрдого у точки плавления, кг/м³. */
  packs: number;
  melts: number; boils: number; fusion: number; vaporization: number;
  heatSolid: number; heatLiquid: number; heatGas: number; /** Теплопроводность твёрдого, жидкого и газа, Вт/(м·К). */
  conductsSolid: number; conducts: number; conductsGas: number; swells: number;
  /** Натяжение у точки кипения, Н/м, и углы у края на стенке, градусы: при каком край наступает и при каком отступает. Между ними он стоит. */
  tension: number; wets: number; leaves: number;
  /** Вязкость у точки кипения, Па·с, и энергия запуска, Дж/моль: по ней вязкость при любой температуре. */
  viscosity: number; loosens: number;
  /** Преломление жидкого и сколько красного, зелёного и синего гасит метр, 1/м. У металла – миллионы: свет не проходит. */
  bends: number; absorbs: [number, number, number];
  /** Сколько света рассеивает метр жидкого во все стороны поровну, по цветам, 1/м. Не задано – прозрачная. */
  scatters?: [number, number, number];
  /** Растворяется в масле, а не в воде. Разные друг в друге не растворяются: расходятся. */
  oily?: boolean;
  /** Мутность твёрдого: какую часть света рассеивает метр, 1/м. От пузырьков 1,5 · доля / радиус (docs/core-crack.md); пойдёт от скорости замерзания, когда воздух войдёт в книгу. */
  hazes: number;
  /** Цвет: какую долю красного, зелёного и синего отражает сама поверхность (у металла) или мутная толща. */
  tint: [number, number, number];
  /** Рисунок твёрдого: из каких зёрен оно сложено. Не задан – одноцветное. */
  grain?: Grain;
  /** Трение твёрдого о такое же, доля от нажима. У тех, кого знает закон твёрдого, оно вместе с прочностью – в solid/stuffs.hpp. */
  grips?: number;
  /** Сыпучее: трение зёрен друг о друга, доля от нажима – тангенс угла, под которым осыпается куча, – и о стекло. Не задано – не сыпучее. */
  heaps?: number; slides?: number;
  /** Летучесть: множитель к давлению пара. Не задана – как в природе, 0 – не испаряется совсем (таких нет, но для опыта удобно). */
  volatile?: number;
  /** Каким оно висит в воздухе. Не задано – каплями тумана: их размер считается. */
  floats?: Floats;
  /** Сколько его в обычном комнатном воздухе, доля молекул. Не задано – нет. */
  aired?: number;
}

/** Сколько места занимает килограмм при температуре t, м³. То же, что takes в laws/matter.wgsl. */
export const spanOf = (m: Substance, t: number) => t < m.melts ? 1 / m.packs : (1 + m.swells * (t - m.melts)) / m.density;


// Справочные значения (CRC Handbook), по памяти. Углы воды на стекле измерены: 36 ± 3° и 12 ± 6° (arXiv 2407.14555). У остальных угол отступания – оценка. Трение твёрдых спирта, ртути и воздуха не измерено – оценка. Последнее вещество выдумано: в природе такого нет.
export const SUBSTANCES: Substance[] = [
  { name: "Вода", aired: 0.012, /* влажность около 50 % при 20 °C */ density: 998, packs: 917, molar: 0.018015, melts: 273.15, boils: 373.15, fusion: 334e3, vaporization: 2257e3, heatSolid: 2100, heatLiquid: 4186, heatGas: 2030, conductsSolid: 2.2, conducts: 0.6, conductsGas: 0.025, swells: 4e-4, tension: 0.059, wets: 36, leaves: 12, viscosity: 2.8e-4, loosens: 15700, bends: 1.33, absorbs: [0.29, 0.06, 0.012], hazes: 0, /* медленнее 1,5 мкм/с лёд растёт без пузырьков (Bari и Hallett, 1974) */ tint: [0.86, 0.93, 0.97] },
  { name: "Спирт", density: 789, packs: 870, molar: 0.04607, grips: 0.1, melts: 159, boils: 351.4, fusion: 108e3, vaporization: 846e3, heatSolid: 970, heatLiquid: 2440, heatGas: 1430, conductsSolid: 0.2, conducts: 0.17, conductsGas: 0.02, swells: 1.1e-3, tension: 0.0177, wets: 15, leaves: 5, viscosity: 4.3e-4, loosens: 14000, bends: 1.36, absorbs: [0.25, 0.05, 0.02], hazes: 0, tint: [0.9, 0.93, 0.95] },
  { name: "Ртуть", density: 13534, packs: 14190, molar: 0.20059, grips: 0.3, melts: 234.3, boils: 629.9, fusion: 11.4e3, vaporization: 294.7e3, heatSolid: 140, heatLiquid: 139, heatGas: 104, conductsSolid: 28, conducts: 8.5, conductsGas: 0.01, swells: 1.8e-4, tension: 0.39, wets: 130, leaves: 105, viscosity: 9e-4, loosens: 2500, bends: 1.7, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: [0.78, 0.77, 0.78] },
  { name: "Свинец", density: 10660, packs: 11340, molar: 0.2072, melts: 600.6, boils: 2022, fusion: 23e3, vaporization: 866e3, heatSolid: 138, heatLiquid: 147, heatGas: 100, conductsSolid: 31, conducts: 16, conductsGas: 0.02, swells: 1.2e-4, tension: 0.45, wets: 130, leaves: 105, viscosity: 7.8e-4, loosens: 8600, bends: 2, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: [0.62, 0.64, 0.69] },
  { name: "Выдуманное", density: 2500, packs: 2300, molar: 0.09, grips: 0.3, melts: 310, boils: 420, fusion: 60e3, vaporization: 400e3, heatSolid: 900, heatLiquid: 1500, heatGas: 800, conductsSolid: 3, conducts: 2, conductsGas: 0.02, swells: 8e-4, tension: 0.04, wets: 40, leaves: 15, viscosity: 1e-3, loosens: 12000, bends: 1.4, absorbs: [0.8, 5, 1.8], hazes: 20, tint: [0.85, 0.55, 0.75] },
];
export const WATER = SUBSTANCES[0]!, LEAD = SUBSTANCES[3]!;
/** Вода с каплей синего красителя, как в опытах со стеклом: иначе в заполненном ходе её не видно. От воды отличается только тем, сколько гасит света. */
export const DYED: Substance = { ...WATER, absorbs: [7, 1.6, 0.6] };
/** Густые. Вязкость при 20 °C: масло 0,065, глицерин 1,41 Па·с, энергия запуска – по двум точкам, 20 и 60 °C, по памяти. Мёд измерен: 14,1 Па·с при 20 °C и 1,35 при 40 (docs/library.md); от сорта и влаги он бывает от 2 до 270. Остальное – по памяти.
 * Закон вязкости от тепла верен между комнатой и 60 °C; у точки кипения это число для счёта, а не измеренное. Мёд не кипит, а разлагается: кипящая в нём вода пока не отдельно, поэтому он не испаряется совсем. */
export const OIL: Substance = { name: "Масло", oily: true, density: 935, packs: 960, molar: 0.88, grips: 0.1, melts: 256, boils: 620, fusion: 150e3, vaporization: 200e3, heatSolid: 1800, heatLiquid: 1970, heatGas: 2000, conductsSolid: 0.2, conducts: 0.17, conductsGas: 0.02, swells: 7.2e-4, tension: 0.033, wets: 20, leaves: 7, viscosity: 1.4e-4, loosens: 28500, bends: 1.474, absorbs: [1.5, 4, 60], hazes: 300, tint: [0.95, 0.9, 0.6], volatile: 0 };
export const GLYCERIN: Substance = { name: "Глицерин", density: 1261, packs: 1300, molar: 0.0921, grips: 0.1, melts: 291, boils: 563, fusion: 199e3, vaporization: 970e3, heatSolid: 1500, heatLiquid: 2430, heatGas: 1700, conductsSolid: 0.3, conducts: 0.285, conductsGas: 0.02, swells: 5e-4, tension: 0.063, wets: 20, leaves: 7, viscosity: 1.59e-5, loosens: 58000, bends: 1.473, absorbs: [0.6, 0.3, 0.3], hazes: 300, tint: [0.95, 0.95, 0.95] };
export const HONEY: Substance = { name: "Мёд", density: 1420, packs: 1450, molar: 0.18, grips: 0.1, melts: 230, boils: 420, fusion: 100e3, vaporization: 1000e3, heatSolid: 1500, heatLiquid: 2300, heatGas: 1700, conductsSolid: 0.4, conducts: 0.35, conductsGas: 0.02, swells: 4e-4, tension: 0.055, wets: 30, leaves: 10, viscosity: 2.12e-4, loosens: 89600, bends: 1.49, absorbs: [2.5, 16, 110], hazes: 300, tint: [0.95, 0.7, 0.3], volatile: 0 };
/** Молоко: вода с каплями жира и белка. Рассеяние и поглощение цельного – Jensen и др., 2001, по памяти; у двухпроцентного около 1100 1/м в красном (arXiv 2102.12907). Вязкость 2 мПа·с и плотность – по памяти. */
export const MILK: Substance = { ...WATER, name: "Молоко", density: 1030, viscosity: 5.6e-4, scatters: [2550, 3210, 3770], absorbs: [1.1, 2.4, 14] };
/** Вода с одним процентом красного красителя для силикона: рассеяние и поглощение самого красителя – Papas и др., 2013. Плотность воды. */
export const INK: Substance = { ...WATER, name: "Краска", scatters: [1700, 0.1, 20], absorbs: [100, 11000, 5000] };
/** Сыпучие. Плотность – вместе с пустотами. Трение шариков (0,44) и природных зёрен о стекло (0,3) измерено: Rousseau и др., 2022. Углы кучи остальных – таблица EngineeringToolbox: песок 35°, щебень 40°, пшеница 28°. Насыпная плотность песка, щебня и пшеницы, тепло – по памяти. О стекло у песка и щебня взято то же 0,3, у пшеницы – оценка.
 * Вязкость – воздуха между зёрнами: своей у них нет. Рассеяние – из размера зерна, цвет – из того, сколько света сухая куча отражает; оценка. */
const LOOSE = { molar: 0.0601, melts: 1986, boils: 2503, fusion: 148e3, vaporization: 1.1e7, heatSolid: 800, heatLiquid: 1300, heatGas: 1000, conductsSolid: 0.3, conducts: 0.3, conductsGas: 0.02, swells: 0, tension: 0, wets: 90, leaves: 90, viscosity: 1.8e-5, loosens: 0, bends: 1, hazes: 0, volatile: 0 } satisfies Partial<Substance>;
export const SAND: Substance = { ...LOOSE, name: "Песок", density: 1600, packs: 1600, heaps: 0.7, slides: 0.3, scatters: [4000, 4000, 4000], absorbs: [60, 190, 560], tint: [0.76, 0.6, 0.42],
  grain: { size: [0.0015, 0.0015, 0.0015], varies: 0.35, parts: [{ share: 0.6, tint: [0.8, 0.64, 0.42] }, { share: 0.25, tint: [0.88, 0.82, 0.72] }, { share: 0.1, tint: [0.66, 0.42, 0.26] }, { share: 0.05, tint: [0.3, 0.22, 0.16] }] } };
export const BEADS: Substance = { ...LOOSE, name: "Стеклянные шарики", density: 1470, packs: 1470, heaps: 0.44, slides: 0.23, scatters: [4000, 4000, 4000], absorbs: [12, 8, 8], tint: [0.85, 0.88, 0.88],
  grain: { size: [0.003, 0.003, 0.003], varies: 0.25, parts: [{ share: 1, tint: [0.85, 0.88, 0.88] }] } };
export const GRAVEL: Substance = { ...LOOSE, name: "Щебень", density: 1520, packs: 1520, heaps: 0.84, slides: 0.3, scatters: [4000, 4000, 4000], absorbs: [480, 520, 560], tint: [0.45, 0.44, 0.42],
  grain: { size: [0.01, 0.01, 0.01], varies: 0.5, parts: [{ share: 0.7, tint: [0.45, 0.44, 0.42] }, { share: 0.3, tint: [0.58, 0.55, 0.52] }] } };
export const WHEAT: Substance = { ...LOOSE, name: "Пшеница", density: 770, packs: 770, heaps: 0.53, slides: 0.3, scatters: [4000, 4000, 4000], absorbs: [70, 320, 1500], tint: [0.74, 0.52, 0.26],
  grain: { size: [0.004, 0.004, 0.004], varies: 0.4, parts: [{ share: 0.8, tint: [0.76, 0.54, 0.28] }, { share: 0.2, tint: [0.6, 0.36, 0.16] }] } };
// Из чего сосуды. Тот же паспорт: стенка отличается от воды только числами. У стекла нет точки плавления, 1000 К – размягчение.
export const GLASS: Substance = { name: "Стекло", density: 2500, packs: 2500, molar: 0.0601, melts: 1000, boils: 2500, fusion: 1e5, vaporization: 1e7, heatSolid: 840, heatLiquid: 1300, heatGas: 800, conductsSolid: 1, conducts: 1, conductsGas: 0.02, swells: 2.7e-5, tension: 0.3, wets: 0, leaves: 0, viscosity: 1, loosens: 3e5, bends: 1.52, absorbs: [1.7, 0.45, 0.9], hazes: 0, tint: [0.9, 0.95, 0.93] };
// Воздух – сухая смесь азота и кислорода как одно вещество. Когда дойдём до горения, разделится на два.
export const AIR: Substance = { name: "Воздух", aired: 0.988, density: 870, packs: 1000, molar: 0.02896, grips: 0.1, melts: 60, boils: 78.8, fusion: 25.7e3, vaporization: 199e3, heatSolid: 1000, heatLiquid: 2000, heatGas: 1005, conductsSolid: 0.2, conducts: 0.14, conductsGas: 0.026, swells: 3e-3, tension: 0.009, wets: 0, leaves: 0, viscosity: 1.7e-4, loosens: 1500, bends: 1.0003, absorbs: [0, 0, 0], hazes: 8, tint: [1, 1, 1] };
export const ALUMINIUM: Substance = { name: "Алюминий", density: 2700, packs: 2700, molar: 0.02698, grips: 1.0, melts: 933.5, boils: 2743, fusion: 397e3, vaporization: 10.9e6, heatSolid: 900, heatLiquid: 1180, heatGas: 770, conductsSolid: 237, conducts: 90, conductsGas: 0.02, swells: 6.9e-5, tension: 0.86, wets: 0, leaves: 0, viscosity: 6e-4, loosens: 16500, bends: 1.1, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: [0.91, 0.92, 0.92] };
// Твёрдое для сцен. Числа справочные, по памяти.
/** Следы проката: тонкие полосы вдоль, одна чуть светлее другой. */
const ROLLED: Grain = { size: [0.002, 0.4, 0.002], varies: 0.16, parts: [{ share: 1, tint: [0.56, 0.57, 0.58] }] };
export const STEEL: Substance = { name: "Сталь", density: 7000, packs: 7870, molar: 0.05585, melts: 1750, boils: 3134, fusion: 250e3, vaporization: 6.1e6, heatSolid: 490, heatLiquid: 820, heatGas: 450, conductsSolid: 45, conducts: 35, conductsGas: 0.02, swells: 1.2e-4, tension: 1.2, wets: 130, leaves: 105, viscosity: 1e-3, loosens: 41000, bends: 2, absorbs: [1e7, 1e7, 1e7], hazes: 0, tint: blend(ROLLED), grain: ROLLED };
/** Полевой шпат, кварц и слюда. */
const MINERALS: Grain = { size: [0.006, 0.006, 0.006], varies: 0.2, parts: [{ share: 0.62, tint: [0.62, 0.47, 0.40] }, { share: 0.29, tint: [0.52, 0.51, 0.50] }, { share: 0.09, tint: [0.06, 0.06, 0.07] }] };
export const GRANITE: Substance = { name: "Гранит", density: 2450, packs: 2790, molar: 0.065, melts: 1500, boils: 3500, fusion: 3e5, vaporization: 1e7, heatSolid: 790, heatLiquid: 1400, heatGas: 800, conductsSolid: 2.8, conducts: 1.5, conductsGas: 0.02, swells: 6e-5, tension: 0.3, wets: 0, leaves: 0, viscosity: 1, loosens: 2e5, bends: 1.54, absorbs: [1e5, 1e5, 1e5], hazes: 0, tint: blend(MINERALS), grain: MINERALS };
/** Цементный раствор: серый, зёрен не видно. Тепловые числа – как у гранита, пока он нигде не греется. */
export const MORTAR: Substance = { name: "Раствор", density: 2200, packs: 2200, molar: 0.065, grips: 0.7, melts: 1500, boils: 3500, fusion: 3e5, vaporization: 1e7, heatSolid: 790, heatLiquid: 1400, heatGas: 800, conductsSolid: 2.8, conducts: 1.5, conductsGas: 0.02, swells: 6e-5, tension: 0.3, wets: 0, leaves: 0, viscosity: 1, loosens: 2e5, bends: 1.54, absorbs: [1e5, 1e5, 1e5], hazes: 0, tint: [0.56, 0.56, 0.53] };
/** Сшитая резина с сажей. Не плавится, а разлагается: 500 К – предел, дальше это уже другое вещество. По памяти. */
export const RUBBER: Substance = { name: "Резина", density: 970, packs: 970, molar: 0.068, melts: 500, boils: 900, fusion: 1e5, vaporization: 1e6, heatSolid: 1900, heatLiquid: 2000, heatGas: 1500, conductsSolid: 0.16, conducts: 0.16, conductsGas: 0.02, swells: 6.6e-4, tension: 0.03, wets: 90, leaves: 60, viscosity: 1e3, loosens: 50000, bends: 1.52, absorbs: [1e5, 1e5, 1e5], hazes: 0, tint: [0.42, 0.05, 0.05] };
/** Из чего сделан шар для опыта: непрозрачное, неразрушимое, плотность – какую скажут. Остальное – как у резины: в холодной жидкости оно ни на что не влияет. */
export const BALL = (packs: number): Substance => ({ ...RUBBER, name: "Шар", density: packs, packs, grips: 0.5 });
/** Светлая весенняя древесина и тёмная летняя, волокна вдоль доски. */
const FIBRES: Grain = { size: [0.25, 0.007, 0.007], varies: 0.15, parts: [{ share: 0.7, tint: [0.68, 0.49, 0.29] }, { share: 0.3, tint: [0.46, 0.29, 0.14] }] };
/** Сосна не плавится: в жизни она раньше обуглится. Пока горения нет, точка плавления стоит заведомо выше всего, что здесь бывает. */
export const PINE: Substance = { name: "Сосна", density: 570, packs: 570, molar: 0.162, melts: 3000, boils: 4000, fusion: 1e5, vaporization: 1e6, heatSolid: 1600, heatLiquid: 1600, heatGas: 1600, conductsSolid: 0.13, conducts: 0.13, conductsGas: 0.02, swells: 0, tension: 0.03, wets: 40, leaves: 15, viscosity: 1, loosens: 2e5, bends: 1.5, absorbs: [1e4, 1e4, 1e4], hazes: 0, tint: blend(FIBRES), grain: FIBRES };
// То, что летает. Дым тления – капельки смол; гасит 2–15 м²/г, рассеивает 0,8–1,0 погашенного; копоть – 8,7 м²/г (docs/library.md). Размеры, плотности крупинок и цвет муки и песка – по памяти. Тепло – как у песка: весят они мало, и на ответ это не влияет.
/** Белый дым: тлеет дерево, бумага, благовония. */
export const SMOKE: Substance = { ...LOOSE, name: "Дым", density: 1100, packs: 1100, absorbs: [1e4, 1e4, 1e4], tint: [0.75, 0.7, 0.6], floats: { speck: 3e-7, grit: 1100, glints: [0.93, 0.94, 0.96], ahead: 0.6, stops: 5000 } };
/** Чёрный дым: сажа коптящего пламени. */
export const SOOT: Substance = { ...LOOSE, name: "Копоть", density: 1800, packs: 1800, absorbs: [1e5, 1e5, 1e5], tint: [0.04, 0.04, 0.04], floats: { speck: 1e-6, grit: 1800, glints: [0.2, 0.2, 0.2], ahead: 0.6, stops: 8700, bead: 3e-8 } };
export const FLOUR: Substance = { ...LOOSE, name: "Мука", density: 600, packs: 600, absorbs: [1e4, 1e4, 1e4], tint: [0.9, 0.87, 0.8], floats: { speck: 4e-5, grit: 1450, glints: [0.98, 0.96, 0.91], ahead: 0.7 } };
/** Мелкий песок, две десятых миллиметра. */
export const SILT: Substance = { ...SAND, name: "Мелкий песок", absorbs: [1e4, 1e4, 1e4], floats: { speck: 2e-4, grit: 2650, glints: [0.9, 0.8, 0.64], ahead: 0.6 } };
