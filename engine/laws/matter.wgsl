// Смесь: сколько каких веществ и сколько энергии. Одна на всех, кто что-либо несёт.
// Энергия у каждого вещества считается от одного нуля – твёрдое при температуре плавления. Поэтому лёд, вода и пар
// отличаются только числом джоулей, и превращение само по себе тепла не создаёт.
// part – какую долю целой частицы она занимает по объёму: считает take, когда состав или тепло меняются.
// jet – частица ещё в сплошной струе (strand): через сколько секунд за ней вышла следующая, ноль – не в струе; apart – частица едет с телом, а не с жидкостью: сама она здесь только греется, тает и весит.
struct Mix { kg: array<f32, 8>, heat: f32, jet: f32, apart: f32, part: f32 }
const MOLAR_GAS = 8.314;
fn gasHeat(k: u32, t: f32) -> f32 { let m = world.kind[k]; return m.fusion + m.heatLiquid * (m.boils - m.melts) + m.vaporization + m.heatGas * (t - m.boils); }
fn denseHeat(k: u32, t: f32) -> f32 { let m = world.kind[k]; return select(m.fusion + m.heatLiquid * (t - m.melts), m.heatSolid * (t - m.melts), t < m.melts); }
fn massOf(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += (*m).kg[k]; } return s; }
fn molesOf(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += max((*m).kg[k], 0f) / world.kind[k].molar; } return s; }
// Сколько места занимает килограмм вещества, у которого доля f застыла, м³. Единственное место, откуда берутся объём и плотность:
// твёрдое бывает просторнее жидкого (лёд) или теснее (свинец), тёплое просторнее холодного.
fn takes(k: u32, t: f32, f: f32) -> f32 { let w = world.kind[k]; return mix((1 + w.swells * max(t - w.melts, 0f)) / w.density, 1 / w.packs, f); }
// Сколько места занимает плотное, м³.
fn bulkOf(m: ptr<function, Mix>, t: f32) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { if ((*m).kg[k] > 0) { s += (*m).kg[k] * takes(k, t, settled(m, k, t)); } } return s; }
// Температура газа вместе с висящими в нём каплями: теплоёмкости складываются.
fn gasWarmth(m: ptr<function, Mix>, fog: ptr<function, Mix>) -> f32 {
  var h = (*m).heat; var c = 0f;
  for (var k = 0u; k < world.kinds; k++) {
    let w = world.kind[k]; let q = max((*m).kg[k], 0f); let f = max((*fog).kg[k], 0f);
    // Крупинки своего размера – твёрдые, капли тумана – жидкие.
    let firm_ = w.speck > 0; h -= q * gasHeat(k, 0f) + f * select(w.fusion - w.heatLiquid * w.melts, -w.heatSolid * w.melts, firm_); c += q * w.heatGas + f * select(w.heatLiquid, w.heatSolid, firm_);
  }
  // Газа так мало, что единица книги меняет его температуру на градус и больше: измерить её нельзя. Иначе такой пузырёк
  // «остывал» бы до сжижения воздуха, а потом взрывался. На энергию это не влияет.
  return select(world.outsideWarmth, clamp(h / max(c, 1e-20), 1f, 4000f), c > world.joule);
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
// Какая доля вещества k уже выстроилась в твёрдое. У точки плавления температура стоит, а доля меняется: её говорит тепло.
fn settled(m: ptr<function, Mix>, k: u32, t: f32) -> f32 {
  let w = world.kind[k]; let kg = (*m).kg[k];
  if (kg <= 0) { return 0f; }
  if (t < w.melts - 0.01) { return 1f; } if (t > w.melts + 0.01) { return 0f; }
  var h = (*m).heat; for (var n = 0u; n < world.kinds; n++) { if (n != k) { h -= (*m).kg[n] * denseHeat(n, t); } }
  return clamp(1 - h / (kg * w.fusion), 0f, 1f);
}
// Доля твёрдого во всей смеси, по массе.
fn firm(m: ptr<function, Mix>, t: f32) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += (*m).kg[k] * settled(m, k, t); } return s / max(massOf(m), 1e-30); }
// Плотная укладка крупинок: дальше они упираются друг в друга и каша держит форму (Кригер и Догерти, 1959).
const PACKED = 0.6;
fn stands(m: ptr<function, Mix>) -> bool { return massOf(m) > 0 && firm(m, denseWarmth(m)) > PACKED; }
// Свойства плотной смеси, твёрдого и жидкого вместе. Теплоёмкость, проводимость и расширение – по массе, вязкость – по логарифму (Аррениус, 1887).
struct Blend { density: f32, conducts: f32, heat: f32, swells: f32, viscosity: f32, firm: f32, emits: f32 }
fn blend(m: ptr<function, Mix>, t: f32) -> Blend {
  let all = max(massOf(m), 1e-30); var b = Blend(0, 0, 0, 0, 0, 0, 0); var bulk = 0f;
  for (var k = 0u; k < world.kinds; k++) {
    let x = max((*m).kg[k], 0f) / all; if (x <= 0) { continue; }
    let w = world.kind[k]; let f = settled(m, k, t); b.firm += x * f; bulk += x * takes(k, t, f);
    b.conducts += x * mix(w.conducts, w.conductsSolid, f); b.heat += x * mix(w.heatLiquid, w.heatSolid, f);
    b.swells += x * (1 - f) * w.swells; b.emits += x * w.emits; b.viscosity += x * log(viscosityAt(k, max(t, w.melts)));
  }
  b.density = 1 / max(bulk, 1e-30); b.viscosity = exp(b.viscosity) * pow(max(1 - b.firm / PACKED, 0.001), -1.5); return b;
}
// Натяжение смеси, Н/м: доли складываются.
fn tensionOf(m: ptr<function, Mix>) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { s += max((*m).kg[k], 0f) * world.kind[k].tension; } return s / max(massOf(m), 1e-30); }
// Проводимость смеси при её температуре.
fn conductsAt(m: ptr<function, Mix>, t: f32) -> f32 { var s = 0f; for (var k = 0u; k < world.kinds; k++) { let w = world.kind[k]; s += (*m).kg[k] * mix(w.conducts, w.conductsSolid, settled(m, k, t)); } return max(s / max(massOf(m), 1e-30), 0.0001); }
// Какую часть целой частицы это занимает по объёму. Сразу с дробностью книги: тогда доли частиц клетки складываются ровно в целое и тепло при дележе не теряется.
fn shareOf(m: ptr<function, Mix>, t: f32) -> f32 { return ceil(bulkOf(m, t) * world.rest / (world.size * world.size * world.size) * PARTS) / PARTS; }
// Какого вещества в смеси больше всего.
fn chief(m: ptr<function, Mix>) -> u32 { var n = 0u; for (var k = 1u; k < world.kinds; k++) { if ((*m).kg[k] > (*m).kg[n]) { n = k; } } return n; }
