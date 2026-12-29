// Числа веществ – те же, что в ../matter.h.
import type { Matter } from "./strike";
const NEVER = 1e15, common = { yields: NEVER, hardens: 0, power: 0, draws: NEVER };
export const MATTERS: Record<string, Matter> = {
  "гранит": { ...common, young: 4.76e10, poisson: 0.25, density: 2650, tears: 1e7, cracks: 60, spread: 20, rubs: 0.7 }, "стекло": { ...common, young: 7.2e10, poisson: 0.23, density: 2500, tears: 4.1e7, cracks: 8, spread: 7, rubs: 0.5 },
  "лёд": { ...common, young: 9.1e9, poisson: 0.33, density: 917, tears: 1e6, cracks: 1.6, spread: 5, rubs: 0.1 },
  "сталь": { young: 2.05e11, poisson: 0.29, density: 7850, yields: 2.5e8, hardens: 7e8, power: 0.2, draws: 1, tears: 1.4e9, cracks: 1e5, spread: 40, rubs: 0.6 } };
export const seeded = (s: number) => () => { s = s + 0x6D2B79F5 | 0; let t = Math.imul(s ^ s >>> 15, 1 | s); t = t + Math.imul(t ^ t >>> 7, 61 | t) ^ t; return ((t ^ t >>> 14) >>> 0) / 4294967296; };
