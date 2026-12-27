// Обмен между соседями и превращение на поверхностях. Пишет только в книгу. Пузыри – в grow.
fn solid(j: u32) -> bool { return before[j].w == SOLID && room[j].x == 1; }
fn wet(j: u32) -> bool { return before[j].w == LIQUID && held(j, MAIN) > 0.01 * world.whole / world.rest; }
fn heatOver(i: u32, a: u32, j: u32, b: u32, q: f32) { carry(i, a, j, b, HEAT, q); }
// Проводимость твёрдой клетки: смесь по массам.
fn conductsOf(i: u32) -> f32 {
  var s = 0f; var n = 0f;
  for (var k = 0u; k < world.kinds; k++) { let m = cells[i].body.kg[k]; s += m * world.kind[k].conductsSolid; n += m; }
  return max(s / max(n, 1e-20), 0.0001);
}
// Стенка холоднее пара: он оседает плёнкой и греет стенку. Теплее – плёнка сохнет и её остужает.
fn dew(c: vec3u, i: u32) {
  if (world.spares == 0u || label(i) < 0) { return; }
  var m = cells[i].body; let n = molesOf(&m); let area = world.size * world.size;
  if (n <= 0) { return; }
  let own = max(m.kg[MAIN], 0f) / world.kind[MAIN].molar / n; let p = absolute(press[i]);
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i || !solid(j)) { continue; }
    let t = seen[j].x;
    let out = clamp(leaving(MAIN, t, p, own, 1f) * area * world.dt, -0.05 * max(m.kg[MAIN], 0f), max(cells[i].film.kg[MAIN], 0f) / 6);
    let kg = carry(i, FILM, i, BODY, MAIN, out);
    if (kg == 0) { continue; }
    // Пар уносит всё своё тепло. Плёнка отдаёт столько, сколько в ней было, остальное – стенка.
    let steam = kg * gasHeat(MAIN, select(seen[i].x, t, kg > 0));
    let water = kg * denseHeat(MAIN, max(t, world.kind[MAIN].melts));
    heatOver(i, FILM, i, BODY, water); heatOver(j, BODY, i, BODY, steam - water);
  }
}
fn wall(c: vec3u, i: u32) {
  let s = world.size; let mine = conductsOf(i); let thick = room[i].w;
  if (room[i].y > 0) { leave(i, BODY, HEAT, -room[i].y * s * s * world.dt); }
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); let edge = j == i || (k > 2u && c[k - 3u] + 1u >= world.cells[k - 3u]);
    // Снаружи воздух комнаты и излучение вместе: около 10 Вт/(м²·К), из опыта. В пустоте этого нет.
    if (edge) { leave(i, BODY, HEAT, select(0f, 10f, world.outside > 0) * (seen[i].x - world.outsideWarmth) * s * s * world.dt); }
    else if (k > 2u && solid(j)) {
      // Вдоль стенки тепло идёт сквозь её толщину, а не сквозь всю клетку.
      let w = 2 / (1 / (mine * thick) + 1 / (conductsOf(j) * room[j].w));
      heatOver(i, BODY, j, BODY, w * (seen[i].x - seen[j].x) * world.dt);
    }
  }
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w; let s = world.size; let dt = world.dt;
  if (me == AIR) { dew(c, i); return; }
  if (solid(i)) { wall(c, i); return; }
  if (!wet(i)) { return; }
  let t = seen[i].x; let p = absolute(press[i]); let m = held(i, MAIN);
  // Жидкость накрыла плёнку: та вливается в неё со своим теплом.
  if (cells[i].film.kg[MAIN] > 0) {
    for (var k = 0u; k < world.kinds; k++) { if (cells[i].film.kg[k] != 0) { carry(i, FILM, i, DENSE, k, cells[i].film.kg[k]); } }
    heatOver(i, FILM, i, DENSE, cells[i].film.heat);
  }
  var face = i;
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i) { continue; }
    if (k > 2u && wet(j)) { heatOver(i, DENSE, j, DENSE, world.kind[MAIN].conducts * s * (t - seen[j].x) * dt); }
    if (solid(j)) {
      let g = length(pull((vec3f(c) + 0.5) * s));
      heatOver(j, BODY, i, DENSE, through(contact(seen[j].x, t, p, g), conductsOf(j), room[j].w) * (seen[j].x - t) * s * s * dt);
    }
    if (gassy(before[j].w) && face == i) { face = j; }
  }
  if (face == i) { return; }
  // С поверхности: каждое вещество в долю своих молекул.
  var air = cells[face].body; let n = max(molesOf(&air), 1e-30); let above = absolute(press[face]); var all = 0f;
  for (var k = 0u; k < world.kinds; k++) { all += held(i, k) / world.kind[k].molar; }
  for (var k = 0u; k < world.kinds; k++) {
    let have = held(i, k);
    if (have <= 0) { continue; }
    var out = leaving(k, t, above, max(air.kg[k], 0f) / world.kind[k].molar / n, have / world.kind[k].molar / all) * s * s * dt;
    if (out > 0) { out = min(out, min(0.3 * have, 0.5 * m * world.kind[MAIN].heatLiquid * max(t - boiling(k, above), 2f) / latent(k, t))); }
    // Осесть может только тот пар, что лежит в этой же клетке.
    out = max(out, -0.9 * max(cells[i].body.kg[k], 0f));
    let kg = carry(i, DENSE, i, BODY, k, out);
    if (kg != 0) { heatOver(i, DENSE, i, BODY, kg * gasHeat(k, select(seen[face].x, t, kg > 0))); }
  }
}
