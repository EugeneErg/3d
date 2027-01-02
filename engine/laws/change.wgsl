// Превращение и обмен. Всё выводится из паспорта вещества k, названий здесь нет.
fn latent(k: u32, t: f32) -> f32 { return max(gasHeat(k, t) - denseHeat(k, max(t, world.kind[k].melts)), 0f); }
// Давление пара над жидкостью: Клапейрон – Клаузиус с теплотой, зависящей от температуры.
fn vapour(k: u32, t: f32) -> f32 {
  let m = world.kind[k]; let d = m.heatGas - m.heatLiquid;
  let a = (m.vaporization - d * m.boils) * (1 / m.boils - 1 / t) + d * log(t / m.boils);
  return m.escapes * ATMOSPHERE * exp(clamp(m.molar / MOLAR_GAS * a, -60f, 12f));
}
// Обратное: при какой температуре давление пара равно данному.
fn boiling(k: u32, p: f32) -> f32 {
  let m = world.kind[k]; if (m.escapes <= 0) { return 5000f; } // не кипит
  let l = log(max(p, 50f) / (m.escapes * ATMOSPHERE));
  var t = 1 / max(1 / m.boils - MOLAR_GAS * l / (m.molar * m.vaporization), 0.0002);
  for (var n = 0; n < 3; n++) { t -= (log(vapour(k, t) / (m.escapes * ATMOSPHERE)) - l) * MOLAR_GAS * t * t / (m.molar * max(latent(k, t), 1f)); }
  return t;
}
// Теплоотдача между поверхностью и спокойным газом, Вт/(м²·К): тёплый сам поднимается вдоль неё (McAdams, 1954).
// Слой у поверхности тоньше клетки. Вязкость газа берём из теплопроводности: число Прандтля у газов около 0,71.
fn rubs(surface: f32, t: f32, density: f32, cp: f32, conducts: f32, g: f32) -> f32 {
  let k = warms(conducts, 0.5 * (surface + t)); let a = k / max(density * cp, 0.01);
  let ra = g * abs(surface - t) / (0.5 * (surface + t) * 0.71 * a * a);
  return max(2 * k / world.size, 0.15 * k * pow(ra, 0.33333));
}
// Проводимость газа при температуре t, если при 300 К она conducts.
fn warms(conducts: f32, t: f32) -> f32 { return conducts * pow(t / 300, 0.82); }
// Вязкость газа, Па·с, через его проводимость: то же число Прандтля.
fn thins(m: ptr<function, Mix>, t: f32) -> f32 {
  var c = 0f; var k = 0f; for (var n = 0u; n < world.kinds; n++) { let q = max((*m).kg[n], 0f); c += q * world.kind[n].heatGas; k += q * world.kind[n].conductsGas; }
  return 0.71 * warms(k, t) / max(c, 1e-30);
}
// Сколько вещества уходит с поверхности, кг/(м²·с). Минус – пар оседает.
// p – давление газа у поверхности, own – доля в нём своего пара, part – доля вещества в самой жидкости (закон Рауля).
// supply – как быстро газ отводит пар, м/с: так же, как тепло (Льюис).
fn leaving(k: u32, t: f32, p: f32, own: f32, part: f32, supply: f32) -> f32 {
  let here = part * vapour(k, t); let there = p * own; let molar = world.kind[k].molar; let slip = 0.04 * sqrt(molar / (6.283 * MOLAR_GAS * t)); if (p <= 1) { return slip * (here - there); }
  // Два сопротивления подряд: сквозь саму поверхность (Герц – Кнудсен) и сквозь чужой газ над ней (Стефан). Давление пара q у самой поверхности – то, при котором оба пропускают поровну.
  // Первое с q убывает, второе растёт, поэтому делим отрезок пополам: ни предела, ни случая «почти кипит» отдельно не нужно.
  let carries = supply * p * molar / (MOLAR_GAS * t); var low = min(here, min(there, 0.999999 * p)); var high = min(max(here, min(there, p)), 0.999999 * p); if (here >= p && carries <= 0) { return slip * (here - p); }
  for (var n = 0; n < 16; n++) { let q = 0.5 * (low + high); if (slip * (here - q) > carries * log((p - min(there, 0.999999 * p)) / (p - q))) { low = q; } else { high = q; } }
  return slip * (here - 0.5 * (low + high));
}
// Вязкость при температуре t: чем теплее, тем легче молекулам сорваться с места (Андраде).
fn viscosityAt(k: u32, t: f32) -> f32 { let m = world.kind[k]; return m.viscosity * exp(clamp(m.loosens / MOLAR_GAS * (1 / t - 1 / m.boils), -20f, 20f)); }
