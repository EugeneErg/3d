// Кипение смеси: каждое вещество даёт своё давление по своей доле молекул (Рауль). Кипит, когда их сумма равна давлению.
// vapour – в какой доле по массе идёт пар, molar и heat – его молярная масса и теплота превращения.
struct Boil { at: f32, molar: f32, heat: f32, vapour: array<f32, 8> }
fn shares(m: ptr<function, Mix>) -> array<f32, 8> {
  var x: array<f32, 8>; let n = max(molesOf(m), 1e-30);
  for (var k = 0u; k < world.kinds; k++) { x[k] = max((*m).kg[k], 0f) / world.kind[k].molar / n; }
  return x;
}
// Раствор – только то, что течёт: твёрдое в нём не участвует и давления пара его не меняет. Само твёрдое – всегда чистое вещество.
fn solution(m: ptr<function, Mix>, t: f32) -> array<f32, 8> { var flows = *m; for (var k = 0u; k < world.kinds; k++) { flows.kg[k] *= 1 - settled(m, k, t); } return shares(&flows); }
fn simmer(x: ptr<function, array<f32, 8>>, p: f32) -> Boil {
  var b: Boil; var t = 0f; var some = 0f;
  for (var k = 0u; k < world.kinds; k++) { if ((*x)[k] > 1e-6) { t += (*x)[k] * boiling(k, p); some += (*x)[k]; } }
  t /= max(some, 1e-6);
  // У чистого ответ уже есть; у смеси уточняем по наклону кривой (Клапейрон – Клаузиус).
  for (var n = 0; n < 5; n++) {
    var sum = 0f; var rise = 0f; b.molar = 0; b.heat = 0; var kg = 0f;
    for (var k = 0u; k < world.kinds; k++) {
      if ((*x)[k] <= 1e-6) { b.vapour[k] = 0; continue; }
      let q = (*x)[k] * vapour(k, t); let l = latent(k, t); let w = world.kind[k].molar;
      sum += q; rise += q * l * w / (MOLAR_GAS * t * t); b.vapour[k] = q * w; b.heat += q * w * l; kg += q * w;
    }
    if (kg <= 0) { b.at = 5000; b.molar = 1; b.heat = 1e9; return b; }
    b.molar = kg / sum; b.heat /= kg; for (var k = 0u; k < world.kinds; k++) { b.vapour[k] /= kg; }
    if (some - 1e-6 <= 0 || abs(sum - max(p, 50f)) < 1e-4 * sum) { break; }
    t = clamp(t - log(sum / max(p, 50f)) * sum / rise, 0.5 * t, 2 * t);
  }
  b.at = t; return b;
}
// Плёнка пара под раскалённым. thin – плотность пара, умноженная на температуру; sink – сколько тепла забирает недогретая жидкость, Вт/м².
const STEFAN = 5.67e-8;
struct Film { at: f32, thin: f32, heat: f32, density: f32, g: f32, emits: f32, sink: f32, vapour: array<f32, 8> }
// Сколько тепла уходит со стенки, что горячее кипения на over, и сколько из него делает пар, Вт/м².
// Толщину плёнки держит равновесие: пар всплывает тем быстрее, чем она толще (Беренсон, 1961), а холодная жидкость его сгущает. Сквозь плёнку ещё и светит.
fn film(f: ptr<function, Film>, over: f32) -> vec2f {
  let t = (*f).at + 0.5 * over; var c = 0f; var k = 0f;
  for (var n = 0u; n < world.kinds; n++) { c += (*f).vapour[n] * world.kind[n].heatGas; k += (*f).vapour[n] * world.kind[n].conductsGas; }
  k *= pow(t / 300, 0.82); let mu = 0.71 * k / max(c, 1f); let wave = sqrt(world.tension / (max((*f).g, 0.0001) * (*f).density));
  let still = over * 0.425 * pow(k * k * k * (*f).thin / t * (*f).g * (*f).density * ((*f).heat + 0.5 * c * over) / (mu * over * wave), 0.25);
  let hot = (*f).at + over; let light = (*f).emits * STEFAN * (pow(hot, 4f) - pow((*f).at, 4f));
  // y – во сколько раз плёнка тоньше, чем в кипящей жидкости: y = y⁻³ + spare.
  let spare = ((*f).sink - light) / max(still, 1e-6); var y = max(1f, spare);
  for (var n = 0; n < 6; n++) { let w = 1 / (y * y * y); y = max(y - (y - w - spare) / (1 + 3 * w / y), 0.1); }
  return vec2f(still * y + light, still / (y * y * y));
}
// Теплоотдача между жидкостью и твёрдой стенкой, Вт/(м²·К). Слой у стенки тоньше клетки, поэтому формулы из опыта:
// жидкость сама ходит вдоль стенки – Nu = 0,15 Ra^(1/3); кипит – Rohsenow, 1952, предел – Zuber, 1959; дальше – плёнка пара.
fn contact(wall: f32, t: f32, p: f32, g: f32, m: Blend, b: Boil, emits: f32) -> f32 {
  // Твёрдое у стенки не ходит и не кипит: тепло идёт сквозь полклетки.
  if (m.firm > PACKED) { return 2 * m.conducts / world.size; }
  let d = abs(wall - t); let mu = m.viscosity; let cp = m.heat;
  let free = 0.15 * m.conducts * pow(g * m.swells * m.density * m.density * cp / (mu * m.conducts), 0.33333); // и на корень третьей степени из разницы температур
  let h = max(2 * m.conducts / world.size, free * pow(d, 0.33333)); let ts = b.at;
  if (wall <= ts || t >= wall) { return h; }
  // Пузырьки: чем горячее стенка, тем их больше, но не больше предела most – дальше они сливаются в сплошной пар.
  let l = b.heat; let thin = p * b.molar / (MOLAR_GAS * ts); let over = wall - ts; let rough = 0.013 * l * (cp * mu / m.conducts) / cp; let bubbles = mu * l * sqrt(g * m.density / world.tension);
  let most = 0.131 * l * sqrt(thin) * pow(world.tension * g * m.density, 0.25); let full = rough * pow(most / max(bubbles, 1e-20), 0.33333);
  if (over <= full) { let j = over / rough; return max(h, bubbles * j * j * j / max(d, 0.01)); }
  // Раскалённая: вода её не касается. Пар под ней держится, пока его рождается не меньше, чем уносят волны: предел Беренсона, 1961.
  let sink = free * pow(max(ts - t, 0f), 1.33333); let least = 0.09 * l * thin * pow(world.tension * g / m.density, 0.25); var v = Film(ts, thin * ts, l, m.density, g, emits, sink, b.vapour);
  var q = film(&v, over);
  if (q.y < least) {
    // Плёнка рвётся и смыкается снова: между пределом пузырьков и самой холодной целой плёнкой – прямая в логарифмах, как на измеренной кривой кипения.
    var lo = over; var hi = max(8 * over, 5000f); for (var n = 0; n < 12; n++) { let mid = sqrt(lo * hi); if (film(&v, mid).y < least) { lo = mid; } else { hi = mid; } }
    q.x = most * pow(film(&v, hi).x / most, log(over / full) / log(hi / full));
  }
  return q.x / d;
}
// То же вместе с половиной толщины самой стенки: ватт на градус от её середины в жидкость.
fn through(h: f32, conducts: f32, thick: f32) -> f32 { return 1 / (1 / h + 0.5 * thick / conducts); }
