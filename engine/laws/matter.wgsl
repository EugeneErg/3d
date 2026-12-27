// Смесь: сколько каких веществ и сколько энергии. Одна на всех, кто что-либо несёт.
// Энергия у каждого вещества считается от одного нуля – твёрдое при температуре плавления. Поэтому лёд, вода и пар
// отличаются только числом джоулей, и превращение само по себе тепла не создаёт.
struct Mix { kg: array<f32, 8>, heat: f32, spare: array<f32, 3> }
const MOLAR_GAS = 8.314;
fn gasHeat(k: u32, t: f32) -> f32 { let m = world.kind[k]; return m.fusion + m.heatLiquid * (m.boils - m.melts) + m.vaporization + m.heatGas * (t - m.boils); }
fn denseHeat(k: u32, t: f32) -> f32 { let m = world.kind[k]; return select(m.fusion + m.heatLiquid * (t - m.melts), m.heatSolid * (t - m.melts), t < m.melts); }
fn massOf(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += (*m).kg[k]; } return s; }
fn molesOf(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += max((*m).kg[k], 0f) / world.kind[k].molar; } return s; }
// Сколько места занимает плотное, м³.
fn bulkOf(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += (*m).kg[k] / world.kind[k].density; } return s; }
// Температура газа вместе с висящими в нём каплями: теплоёмкости складываются.
fn gasWarmth(m: ptr<function, Mix>, fog: ptr<function, Mix>) -> f32 {
  var h = (*m).heat; var c = 0f;
  for (var k = 0u; k < world.kinds; k++) {
    let w = world.kind[k]; let q = max((*m).kg[k], 0f); let f = max((*fog).kg[k], 0f);
    h -= q * gasHeat(k, 0f) + f * (w.fusion - w.heatLiquid * w.melts); c += q * w.heatGas + f * w.heatLiquid;
  }
  return select(world.outsideWarmth, clamp(h / max(c, 1e-20), 1f, 4000f), c > 1e-5 * world.whole);
}
// Доля молекул вещества k в воздухе снаружи.
fn aired(k: u32) -> f32 { return world.air[k / 4u][k % 4u]; }
// Плотность спокойного воздуха снаружи при одной атмосфере, кг/м³.
fn calm() -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += aired(k) * world.kind[k].molar; } return ATMOSPHERE / (MOLAR_GAS * world.outsideWarmth) * s; }
// Температура плотного. У чистого – сразу; у смеси каждое вещество плавится при своей, поэтому ищем делением пополам.
fn denseWarmth(m: ptr<function, Mix>) -> f32 {
  var n = 0u; var one = 0u; let all = massOf(m);
  if (all <= 0) { return world.outsideWarmth; }
  for (var k = 0u; k < world.kinds; k++) { if ((*m).kg[k] > all * 1e-6) { n++; one = k; } }
  if (n == 1u) {
    let p = world.kind[one]; let h = (*m).heat / all;
    if (h < 0) { return max(p.melts + h / p.heatSolid, 1f); }
    return p.melts + max(h - p.fusion, 0f) / p.heatLiquid;
  }
  var lo = 1f; var hi = 6000f;
  for (var s = 0; s < 26; s++) {
    let t = 0.5 * (lo + hi); var h = 0f;
    for (var k = 0u; k < world.kinds; k++) { h += (*m).kg[k] * denseHeat(k, t); }
    if (h > (*m).heat) { hi = t; } else { lo = t; }
  }
  return lo;
}
// Воздух снаружи в месте v (доля клетки).
fn breath(v: f32) -> Mix {
  var m: Mix; let n = world.outside * ATMOSPHERE * world.size * world.size * world.size * v / (MOLAR_GAS * world.outsideWarmth);
  for (var k = 0u; k < world.kinds; k++) { m.kg[k] = n * aired(k) * world.kind[k].molar; m.heat += m.kg[k] * gasHeat(k, world.outsideWarmth); }
  return m;
}
// Свойства плотной смеси. Теплоёмкость, проводимость и расширение – по массе, вязкость – по логарифму (Аррениус, 1887).
struct Blend { density: f32, conducts: f32, heat: f32, swells: f32, viscosity: f32 }
fn blend(m: ptr<function, Mix>, t: f32) -> Blend {
  let all = max(massOf(m), 1e-30); var b = Blend(all / max(bulkOf(m), 1e-30), 0, 0, 0, 0);
  for (var k = 0u; k < world.kinds; k++) {
    let x = max((*m).kg[k], 0f) / all; if (x <= 0) { continue; }
    let w = world.kind[k]; b.conducts += x * w.conducts; b.heat += x * w.heatLiquid; b.swells += x * w.swells * (t - w.melts); b.viscosity += x * log(viscosityAt(k, t));
  }
  b.viscosity = exp(b.viscosity); return b;
}
