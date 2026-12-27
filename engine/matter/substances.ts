/** Паспорт вещества: только числа. Кривые, фазы и давление пара из них считаются. Температуры в кельвинах, остальное в СИ. */
export interface Substance {
  name: string; density: number; molar: number;
  melts: number; boils: number; fusion: number; vaporization: number;
  heatSolid: number; heatLiquid: number; heatGas: number; /** Теплопроводность твёрдого, жидкого и газа, Вт/(м·К). */
  conductsSolid: number; conducts: number; conductsGas: number; swells: number;
  /** Натяжение у точки кипения, Н/м, и угол смачивания стенки, градусы. */
  tension: number; wets: number;
  /** Вязкость у точки кипения, Па·с, и энергия запуска, Дж/моль: по ней вязкость при любой температуре. */
  viscosity: number; loosens: number;
  /** Преломление и сколько света гасит метр, 1/м. */
  bends: number; dims: number;
  /** Летучесть: множитель к давлению пара. Не задана – как в природе, 0 – не испаряется совсем (таких нет, но для опыта удобно). */
  volatile?: number;
}

// Справочные значения (CRC Handbook), по памяти. Последнее вещество выдумано: в природе такого нет.
export const SUBSTANCES: Substance[] = [
  { name: "Вода", density: 998, molar: 0.018015, melts: 273.15, boils: 373.15, fusion: 334e3, vaporization: 2257e3, heatSolid: 2100, heatLiquid: 4186, heatGas: 2030, conductsSolid: 2.2, conducts: 0.6, conductsGas: 0.025, swells: 4e-4, tension: 0.059, wets: 50, viscosity: 2.8e-4, loosens: 15700, bends: 1.33, dims: 0.5 },
  { name: "Спирт", density: 789, molar: 0.04607, melts: 159, boils: 351.4, fusion: 108e3, vaporization: 846e3, heatSolid: 970, heatLiquid: 2440, heatGas: 1430, conductsSolid: 0.2, conducts: 0.17, conductsGas: 0.02, swells: 1.1e-3, tension: 0.0177, wets: 15, viscosity: 4.3e-4, loosens: 14000, bends: 1.36, dims: 0.5 },
  { name: "Ртуть", density: 13534, molar: 0.20059, melts: 234.3, boils: 629.9, fusion: 11.4e3, vaporization: 294.7e3, heatSolid: 140, heatLiquid: 139, heatGas: 104, conductsSolid: 28, conducts: 8.5, conductsGas: 0.01, swells: 1.8e-4, tension: 0.39, wets: 130, viscosity: 9e-4, loosens: 2500, bends: 1.7, dims: 1e7 },
  { name: "Выдуманное", density: 2500, molar: 0.09, melts: 310, boils: 420, fusion: 60e3, vaporization: 400e3, heatSolid: 900, heatLiquid: 1500, heatGas: 800, conductsSolid: 3, conducts: 2, conductsGas: 0.02, swells: 8e-4, tension: 0.04, wets: 40, viscosity: 1e-3, loosens: 12000, bends: 1.4, dims: 1 },
];
export const WATER = SUBSTANCES[0]!;
// Из чего сосуды. Тот же паспорт: стенка отличается от воды только числами. У стекла нет точки плавления, 1000 К – размягчение.
export const GLASS: Substance = { name: "Стекло", density: 2500, molar: 0.0601, melts: 1000, boils: 2500, fusion: 1e5, vaporization: 1e7, heatSolid: 840, heatLiquid: 1300, heatGas: 800, conductsSolid: 1, conducts: 1, conductsGas: 0.02, swells: 2.7e-5, tension: 0.3, wets: 0, viscosity: 1, loosens: 3e5, bends: 1.52, dims: 5 };
// Воздух – сухая смесь азота и кислорода как одно вещество. Когда дойдём до горения, разделится на два.
export const AIR: Substance = { name: "Воздух", density: 870, molar: 0.02896, melts: 60, boils: 78.8, fusion: 25.7e3, vaporization: 199e3, heatSolid: 1000, heatLiquid: 2000, heatGas: 1005, conductsSolid: 0.2, conducts: 0.14, conductsGas: 0.026, swells: 3e-3, tension: 0.009, wets: 0, viscosity: 1.7e-4, loosens: 1500, bends: 1.0003, dims: 0 };
export const ALUMINIUM: Substance = { name: "Алюминий", density: 2700, molar: 0.02698, melts: 933.5, boils: 2743, fusion: 397e3, vaporization: 10.9e6, heatSolid: 900, heatLiquid: 1180, heatGas: 770, conductsSolid: 237, conducts: 90, conductsGas: 0.02, swells: 6.9e-5, tension: 0.86, wets: 0, viscosity: 6e-4, loosens: 16500, bends: 1.1, dims: 1e7 };
