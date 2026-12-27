/** Паспорт вещества: только числа. Кривые, фазы и давление пара из них считаются. Температуры в кельвинах, остальное в СИ. */
export interface Substance {
  name: string; density: number; molar: number;
  melts: number; boils: number; fusion: number; vaporization: number;
  heatSolid: number; heatLiquid: number; heatGas: number; conducts: number; swells: number;
  /** Натяжение у точки кипения, Н/м, и угол смачивания стенки, градусы. */
  tension: number; wets: number;
}

// Справочные значения (CRC Handbook), по памяти. Последнее вещество выдумано: в природе такого нет.
export const SUBSTANCES: Substance[] = [
  { name: "Вода", density: 998, molar: 0.018015, melts: 273.15, boils: 373.15, fusion: 334e3, vaporization: 2257e3, heatSolid: 2100, heatLiquid: 4186, heatGas: 2030, conducts: 0.6, swells: 4e-4, tension: 0.059, wets: 50 },
  { name: "Спирт", density: 789, molar: 0.04607, melts: 159, boils: 351.4, fusion: 108e3, vaporization: 846e3, heatSolid: 970, heatLiquid: 2440, heatGas: 1430, conducts: 0.17, swells: 1.1e-3, tension: 0.0177, wets: 15 },
  { name: "Ртуть", density: 13534, molar: 0.20059, melts: 234.3, boils: 629.9, fusion: 11.4e3, vaporization: 294.7e3, heatSolid: 140, heatLiquid: 139, heatGas: 104, conducts: 8.5, swells: 1.8e-4, tension: 0.39, wets: 130 },
  { name: "Выдуманное", density: 2500, molar: 0.09, melts: 310, boils: 420, fusion: 60e3, vaporization: 400e3, heatSolid: 900, heatLiquid: 1500, heatGas: 800, conducts: 2, swells: 8e-4, tension: 0.04, wets: 40 },
];
export const WATER = SUBSTANCES[0]!;
