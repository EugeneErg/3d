// Превращение и обмен. Всё выводится из паспорта, названий веществ здесь нет.
const GAS = 8.314;
const ROOM = 300f; // количество газа меряем так, что давление = количество · T / 300 / место, в атмосферах

// Теплота килограмма: ноль – твёрдое при температуре плавления.
fn warmth(h: f32) -> f32 {
  if (h < 0) { return max(world.melts + h / world.heatSolid, 1f); }
  if (h < world.fusion) { return world.melts; }
  return world.melts + (h - world.fusion) / world.heatLiquid;
}
fn latent(t: f32) -> f32 { return max(world.vaporization + (world.heatGas - world.heatLiquid) * (t - world.boils), 0f); }

// Давление пара над жидкостью: Клапейрон – Клаузиус с теплотой, зависящей от температуры.
fn vapour(t: f32) -> f32 {
  let d = world.heatGas - world.heatLiquid;
  let a = (world.vaporization - d * world.boils) * (1 / world.boils - 1 / t) + d * log(t / world.boils);
  return ATMOSPHERE * exp(clamp(world.molar / GAS * a, -40f, 12f));
}
// Обратное: при какой температуре давление пара равно данному.
fn boiling(p: f32) -> f32 {
  let l = log(max(p, 50f) / ATMOSPHERE);
  var t = 1 / max(1 / world.boils - GAS * l / (world.molar * world.vaporization), 0.0002);
  for (var k = 0; k < 3; k++) { t -= (log(vapour(t) / ATMOSPHERE) - l) * GAS * t * t / (world.molar * max(latent(t), 1f)); }
  return t;
}

// Сколько вещества уходит с поверхности, кг/(м²·с). Минус – пар оседает.
// p – давление газа у поверхности, share – доля в нём своего пара.
fn leaving(t: f32, p: f32, own: f32) -> f32 {
  let here = vapour(t); let there = p * own;
  // Пар пробирается сквозь чужой газ (закон Стефана). 5 мм/с – подвоз спокойным воздухом.
  var rate = 0f;
  if (p > 1) { rate = 0.005 * p * world.molar / (GAS * t) * log((max(p - there, 0.02 * p)) / max(p - here, 0.02 * p)); }
  // Чужой газ не мешает, когда давление пара выше общего: предел Герца – Кнудсена.
  if (here > p) { rate += 0.04 * (here - p) * sqrt(world.molar / (6.283 * GAS * t)); }
  return rate;
}
// Теплоотдача между жидкостью и пузырём поперечником d, Вт/(м²·К). Nu = 22 у трёхмиллиметрового, растёт как корень из Re.
fn film(d: f32) -> f32 { return 22 * world.conducts / 0.003 * pow(0.003 / max(d, 0.0003), 0.25); }
// Поперечник, при котором пузырь отрывается от стенки: всплытие пересиливает натяжение (Fritz, 1935).
fn parting(g: f32) -> f32 { return 0.0208 * world.wets * sqrt(world.tension / (world.density * max(g, 0.0001))); }
