// Крупинку гонит от тёплого к холодному: с тёплой стороны молекулы бьют сильнее. Скорость, м/с, на перепад steep, К/м (Talbot и др., 1980; множитель скольжения – Cunningham). Сверено с копотью в канале, NIST TN 1985: 0,63 мм/с при 0,6 в опыте.
// bead – поперечник шарика, м; inner, outer – проводимость его и газа, Вт/(м·К); thin – вязкость газа, Па·с; density – кг/м³; molar – кг/моль; t – К.
fn creeps(bead: f32, inner: f32, outer: f32, thin: f32, density: f32, molar: f32, t: f32, steep: f32) -> f32 {
  let path = 2 * thin / (density * sqrt(8 * MOLAR_GAS * t / (3.14159 * molar))); let kn = 2 * path / bead; let slips = 1 + kn * (1.2 + 0.41 * exp(-0.88 / kn)); let r = outer / inner;
  return 2 * 1.17 * (r + 2.18 * kn) * slips / ((1 + 3 * 1.14 * kn) * (1 + 2 * r + 2 * 2.18 * kn)) * thin / density / t * steep;
}
