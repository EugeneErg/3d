// Лишний пар становится туманом, туман в сухом воздухе исчезает. Тепло клетки при этом не меняется: у капель и пара оно общее.
fn holds(k: u32, t: f32, others: f32, p: f32) -> f32 {
  let part = vapour(k, t) / max(p, 1f);
  return select(part / (1 - part) * others * world.kind[k].molar, 1e9, part >= 0.999);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == OUTSIDE) {
    // Край мира – всегда воздух комнаты. Разницу записываем наружу.
    let m = breath(1f);
    for (var k = 0u; k < world.kinds; k++) { let d = cells[i].body.kg[k] - m.kg[k]; if (d != 0) { leave(i, BODY, k, d); } }
    leave(i, BODY, HEAT, cells[i].body.heat - m.heat);
    for (var k = 0u; k < world.kinds; k++) { if (cells[i].grain.kg[k] != 0) { leave(i, GRAIN, k, cells[i].grain.kg[k]); } }
    return;
  }
  if (me != AIR) { return; }
  var m = cells[i].body; var g = cells[i].grain; let p = absolute(press[i]); let n = molesOf(&m);
  if (n <= 0 && massOf(&g) <= 0) { return; }
  for (var k = 0u; k < world.kinds; k++) {
    if (world.kind[k].speck > 0) { continue; } let steam = max(m.kg[k], 0f); let fog = max(g.kg[k], 0f);
    if (steam + fog <= 0) { continue; }
    let others = max(molesOf(&m) - steam / world.kind[k].molar, 0f); let spare = steam - holds(k, gasWarmth(&m, &g), others, p);
    if (spare <= 0 && fog <= 0) { continue; }
    // Сгущаясь, пар греет воздух, и тот удерживает больше. Ищем равновесие делением пополам.
    var lo = select(-fog, 0f, spare > 0); var hi = select(0f, steam, spare > 0); var q = m; var r = g;
    for (var a = 0; a < 16; a++) {
      let d = 0.5 * (lo + hi); q.kg[k] = steam - d; r.kg[k] = fog + d;
      if (steam - d > holds(k, gasWarmth(&q, &r), others, p)) { lo = d; } else { hi = d; }
    }
    let got = carry(i, BODY, i, GRAIN, k, 0.5 * (lo + hi)); m.kg[k] -= got; g.kg[k] += got;
  }
  // Капля падает по тому же закону, что и всякая крупинка. Её размер – сколько плотного пришлось на каждую пылинку. Падает то, что висело до этого шага.
  g = cells[i].grain; for (var k = 0u; k < world.kinds; k++) { if (world.kind[k].speck > 0) { g.kg[k] = 0; } } let all = massOf(&g);
  if (all <= 0) { return; }
  m = cells[i].body; let now = gasWarmth(&m, &g); let s = world.size; let way = pull((vec3f(c) + 0.5) * s); let density = all / bulkOf(&g, now);
  let size = 2 * pow(all / (s * s * s * world.dust * 4.19 * density), 0.33333); let down = length(way); if (down <= 0) { return; }
  let fall = falls(size, density, calm(), max(thins(&m, now), 1e-6), down) / down;
  for (var a = 0u; a < 3u; a++) {
    let j = beside(c, i, select(a, a + 3u, way[a] > 0)); let part = min(abs(way[a]) * fall * world.lapse / s, 0.3);
    if (j == i || part <= 0) { continue; }
    let air = gassy(before[j].w); var lies = false;
    if (!air && before[j].w == LIQUID) { for (var k = 0u; k < world.kinds; k++) { lies = lies || held(bed(j), k) > 0; } }
    for (var k = 0u; k < world.kinds; k++) {
      let kg = max(g.kg[k], 0f) * part;
      if (kg <= 0) { continue; }
      if (air) { let q = carry(i, GRAIN, j, GRAIN, k, kg); carry(i, BODY, j, BODY, HEAT, q * denseHeat(k, now)); }
      else { let to = select(i, bed(j), lies); let home = select(FILM, DENSE, lies); let q = carry(i, GRAIN, to, home, k, kg); carry(i, BODY, to, home, HEAT, q * denseHeat(k, now)); }
    }
  }
}
