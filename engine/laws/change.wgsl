// Превращение и обмен. Всё выводится из паспорта вещества k, названий здесь нет.
const ROOM = 300f; // количество газа меряем так, что давление = количество / место, в атмосферах
fn latent(k: u32, t: f32) -> f32 { return max(gasHeat(k, t) - denseHeat(k, max(t, world.kind[k].melts)), 0f); }
// Давление пара над жидкостью: Клапейрон – Клаузиус с теплотой, зависящей от температуры.
fn vapour(k: u32, t: f32) -> f32 {
  let m = world.kind[k]; let d = m.heatGas - m.heatLiquid;
  let a = (m.vaporization - d * m.boils) * (1 / m.boils - 1 / t) + d * log(t / m.boils);
  return ATMOSPHERE * exp(clamp(m.molar / MOLAR_GAS * a, -60f, 12f));
}
// Обратное: при какой температуре давление пара равно данному.
fn boiling(k: u32, p: f32) -> f32 {
  let m = world.kind[k]; let l = log(max(p, 50f) / ATMOSPHERE);
  var t = 1 / max(1 / m.boils - MOLAR_GAS * l / (m.molar * m.vaporization), 0.0002);
  for (var n = 0; n < 3; n++) { t -= (log(vapour(k, t) / ATMOSPHERE) - l) * MOLAR_GAS * t * t / (m.molar * max(latent(k, t), 1f)); }
  return t;
}
// Сколько вещества уходит с поверхности, кг/(м²·с). Минус – пар оседает.
// p – давление газа у поверхности, own – доля в нём своего пара, part – доля вещества в самой жидкости (закон Рауля).
fn leaving(k: u32, t: f32, p: f32, own: f32, part: f32) -> f32 {
  let here = part * vapour(k, t); let there = p * own; let molar = world.kind[k].molar;
  // Пар пробирается сквозь чужой газ (закон Стефана). 5 мм/с – подвоз спокойным воздухом: уйдёт, когда газ начнёт двигаться.
  var rate = 0f;
  if (p > 1) { rate = 0.005 * p * molar / (MOLAR_GAS * t) * log((max(p - there, 0.02 * p)) / max(p - here, 0.02 * p)); }
  // Чужой газ не мешает, когда давление пара выше общего: предел Герца – Кнудсена.
  if (here > p) { rate += 0.04 * (here - p) * sqrt(molar / (6.283 * MOLAR_GAS * t)); }
  return rate;
}
// Теплоотдача между жидкостью и пузырём поперечником d, Вт/(м²·К). Nu = 22 у трёхмиллиметрового, растёт как корень из Re.
fn film(d: f32) -> f32 { return 22 * world.kind[MAIN].conducts / 0.003 * pow(0.003 / max(d, 0.0003), 0.25); }
// Поперечник, при котором пузырь отрывается от стенки: всплытие пересиливает натяжение (Fritz, 1935).
fn parting(g: f32) -> f32 { return 0.0208 * world.wets * sqrt(world.tension / (world.density * max(g, 0.0001))); }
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
