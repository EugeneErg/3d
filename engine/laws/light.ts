import { FLOOR, SKY, type Light } from "../matter/lights";
import { STEFAN } from "./nature";
import type { Vec3 } from "../math/vector";

/** Три длины волны, по которым ведём свет, мкм: красная, зелёная, синяя. */
const WAVES: Vec3 = [0.61, 0.55, 0.465];
/** Закон Планка, Вт/(м²·ср·мкм). Постоянные – природа. */
const planck = (wave: number, t: number) => 1.191e8 / wave ** 5 / (Math.exp(14388 / (wave * t)) - 1);

/** Яркость поверхности источника. Цвет даёт температура, силу – мощность: у матовой лампы она меньше, чем у чёрного тела. */
export function glowOf(light: Light): Vec3 {
  const share = light.power / (4 * Math.PI * light.radius ** 2 * STEFAN * light.heat ** 4);
  return WAVES.map(w => planck(w, light.heat) * share) as Vec3;
}

/** Что доходит до сцены: яркость источника, свет над воздухом и свет неба. Глаз привыкает: белый лист посреди сцены он видит белым. */
export function arrives(light: Light, away: number, up: number): { glow: Vec3; above: Vec3; dome: Vec3; walls: Vec3; burn: Vec3 } {
  const glow = glowOf(light), size = light.radius / away, sent = glow.map(g => Math.PI * g * size * size) as Vec3;
  const through = SKY.map(s => light.around === "sky" ? Math.exp(-s / up) : 1);
  // Половина того, что воздух отнял у солнца, приходит с неба, половина уходит в космос.
  // В комнате свет ходит между стенами, пока не погаснет: шар Ульбрихта.
  const { around } = light, room = around === "sky" ? 0 : 4 * Math.PI * away * away * around.returns / (around.area * (1 - around.returns));
  const dome = sent.map((e, c) => around === "sky" ? 0.5 * e * up * (1 - through[c]!) : e * room), sheet = sent.map((e, c) => (e * up * through[c]! + dome[c]!) * 0.8 / Math.PI);
  // К силе света глаз привыкает полностью, к цвету – тем полнее, чем светлее: степень D из опытов (CIECAM02). Светлота серого листа, кд/м²: 683 лм/Вт, ширина кривой зрения 0,107 мкм, серое – пятая часть белого.
  const seen = 683 * 0.107 * sheet[1]! / 0.8 * 0.2, used = 1 - Math.exp(-(seen + 42) / 92) / 3.6;
  // Белый лист виден таким, какую долю света отражает; 0,6 – с этим светом мерили кривую плёнки (eye.wgsl).
  const eye = sheet.map(l => 0.8 * 0.6 / (l ** used * sheet[1]! ** (1 - used)));
  return { glow: glow.map((g, c) => g * through[c]! * eye[c]!) as Vec3, above: sent.map((e, c) => around === "sky" ? e * eye[c]! : 0) as Vec3, dome: dome.map((d, c) => d * eye[c]!) as Vec3, walls: dome.map((d, c) => around === "sky" ? 0 : d * eye[c]! / Math.PI) as Vec3, burn: WAVES.map((w, c) => 1.191e8 / w ** 5 * eye[c]!) as Vec3 };
}
/** Постоянная Планка на длину волны, К: 14388 мкм·К. */
export const BURNS = WAVES.map(w => 14388 / w) as Vec3;
export { FLOOR, SKY };
