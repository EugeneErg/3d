// Превращение и обмен. Всё выводится из паспорта вещества k, названий здесь нет.
const ROOM = 300f; // количество газа меряем так, что давление = количество / место, в атмосферах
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
  let k = conducts * pow(0.5 * (surface + t) / 300, 0.82); let a = k / max(density * cp, 0.01);
  let ra = g * abs(surface - t) / (0.5 * (surface + t) * 0.71 * a * a);
  return max(2 * k / world.size, 0.15 * k * pow(ra, 0.33333));
}
// Сколько вещества уходит с поверхности, кг/(м²·с). Минус – пар оседает.
// p – давление газа у поверхности, own – доля в нём своего пара, part – доля вещества в самой жидкости (закон Рауля).
// supply – как быстро газ отводит пар, м/с: так же, как тепло (Льюис).
fn leaving(k: u32, t: f32, p: f32, own: f32, part: f32, supply: f32) -> f32 {
  let here = part * vapour(k, t); let there = p * own; let molar = world.kind[k].molar;
  var rate = 0f;
  if (p > 1) { rate = supply * p * molar / (MOLAR_GAS * t) * log((max(p - there, 0.02 * p)) / max(p - here, 0.02 * p)); }
  // Чужой газ не мешает, когда давление пара выше общего: предел Герца – Кнудсена.
  if (here > p) { rate += 0.04 * (here - p) * sqrt(molar / (6.283 * MOLAR_GAS * t)); }
  return rate;
}
// Вязкость при температуре t: чем теплее, тем легче молекулам сорваться с места (Андраде).
fn viscosityAt(k: u32, t: f32) -> f32 { let m = world.kind[k]; return m.viscosity * exp(clamp(m.loosens / MOLAR_GAS * (1 / t - 1 / m.boils), -20f, 20f)); }
// Теплоотдача между жидкостью и твёрдой стенкой, Вт/(м²·К). Слой у стенки тоньше клетки, поэтому формулы из опыта:
// жидкость сама ходит вдоль стенки – Nu = 0,15 Ra^(1/3); кипит – Rohsenow, 1952, предел – Zuber, 1959.
fn contact(wall: f32, t: f32, p: f32, g: f32) -> f32 {
  let m = world.kind[MAIN]; let d = abs(wall - t); let mu = viscosityAt(MAIN, t); let cp = m.heatLiquid;
  let free = 0.15 * m.conducts * pow(g * m.swells * d * m.density * m.density * cp / (mu * m.conducts), 0.33333);
  let h = max(2 * m.conducts / world.size, free); let ts = boiling(MAIN, p);
  if (wall <= ts || t >= wall) { return h; }
  let l = latent(MAIN, ts); let thin = p * m.molar / (MOLAR_GAS * ts);
  let j = cp * (wall - ts) / (0.013 * l * (cp * mu / m.conducts));
  let most = 0.131 * l * sqrt(thin) * pow(world.tension * g * m.density, 0.25);
  return max(h, min(mu * l * sqrt(g * m.density / world.tension) * j * j * j, most) / max(d, 0.01));
}
// То же вместе с половиной толщины самой стенки: ватт на градус от её середины в жидкость.
fn through(h: f32, conducts: f32, thick: f32) -> f32 { return 1 / (1 / h + 0.5 * thick / conducts); }
