// Лишний пар становится туманом, туман в сухом воздухе исчезает. Тепло клетки при этом не меняется: у капель и пара оно общее.
fn holds(t: f32, others: f32, p: f32) -> f32 {
  let part = vapour(MAIN, t) / max(p, 1f);
  return select(part / (1 - part) * others * world.kind[MAIN].molar, 1e9, part >= 0.999);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == OUTSIDE) {
    // Край мира – всегда воздух комнаты. Разницу записываем наружу.
    let m = breath(1f);
    for (var k = 0u; k < world.kinds; k++) { let d = cells[i].body.kg[k] - m.kg[k]; if (d != 0) { leave(i, BODY, k, d); } }
    leave(i, BODY, HEAT, cells[i].body.heat - m.heat);
    if (cells[i].grain.kg[MAIN] != 0) { leave(i, GRAIN, MAIN, cells[i].grain.kg[MAIN]); }
    return;
  }
  if (me != AIR) { return; }
  var m = cells[i].body; let steam = max(m.kg[MAIN], 0f); let fog = max(cells[i].grain.kg[MAIN], 0f);
  if (steam + fog <= 0) { return; }
  let p = absolute(press[i]); let others = max(molesOf(&m) - steam / world.kind[MAIN].molar, 0f);
  let now = gasWarmth(&m, fog); let spare = steam - holds(now, others, p);
  if (spare > 0 || fog > 0) {
    // Сгущаясь, пар греет воздух, и тот удерживает больше. Ищем равновесие делением пополам.
    var lo = select(-fog, 0f, spare > 0); var hi = select(0f, steam, spare > 0);
    for (var n = 0; n < 16; n++) {
      let d = 0.5 * (lo + hi); var q = m; q.kg[MAIN] = steam - d;
      if (steam - d > holds(gasWarmth(&q, fog + d), others, p)) { lo = d; } else { hi = d; }
    }
    carry(i, BODY, i, GRAIN, MAIN, 0.5 * (lo + hi));
  }
  // Капля падает по Стоксу. Её размер – сколько воды пришлось на каждую пылинку.
  if (fog <= 0) { return; }
  let s = world.size; let g = pull((vec3f(c) + 0.5) * s);
  let r = pow(fog / (s * s * s * world.dust * 4.19 * world.kind[MAIN].density), 0.33333);
  let fall = 0.2222 * world.kind[MAIN].density * r * r / 1.8e-5; // вязкость воздуха, Па·с
  for (var a = 0u; a < 3u; a++) {
    let j = beside(c, i, select(a, a + 3u, g[a] > 0)); let kg = fog * min(abs(g[a]) * fall * world.dt / s, 0.3);
    if (j == i || kg <= 0) { continue; }
    if (gassy(before[j].w)) { let q = carry(i, GRAIN, j, GRAIN, MAIN, kg); carry(i, BODY, j, BODY, HEAT, q * denseHeat(MAIN, now)); }
    else { let to = select(i, j, before[j].w == LIQUID && held(j, MAIN) > 0); let home = select(FILM, DENSE, to == j);
      let q = carry(i, GRAIN, to, home, MAIN, kg); carry(i, BODY, to, home, HEAT, q * denseHeat(MAIN, now)); }
  }
}
