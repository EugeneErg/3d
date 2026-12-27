// Обмен между соседями и превращение. Пишет только в книгу.
fn solid(j: u32) -> bool { return before[j].w == SOLID && room[j].x == 1; }
fn wet(j: u32) -> bool { return before[j].w == LIQUID && held(j, MAIN) > 0.01 * world.whole / world.rest; }
fn heatOver(i: u32, a: u32, j: u32, b: u32, q: f32) { carry(i, a, j, b, HEAT, q); }
// Проводимость твёрдой клетки: смесь по массам.
fn conductsOf(i: u32) -> f32 {
  var s = 0f; var n = 0f;
  for (var k = 0u; k < world.kinds; k++) { let m = cells[i].body.kg[k]; s += m * world.kind[k].conductsSolid; n += m; }
  return max(s / max(n, 1e-20), 0.0001);
}
// Теплоотдача газа клетки i у поверхности с температурой t и как быстро он отводит пар.
fn touch(i: u32, t: f32, g: f32) -> vec2f {
  var m = cells[i].body; let all = max(massOf(&m), 1e-20); var c = 0f; var k = 0f;
  for (var n = 0u; n < world.kinds; n++) { let q = max(m.kg[n], 0f) / all; c += q * world.kind[n].heatGas; k += q * world.kind[n].conductsGas; }
  let density = all * absolute(press[i]) / ATMOSPHERE / max(seen[i].y * world.size * world.size * world.size, 1e-20);
  if (seen[i].y < 0.001 || c <= 0) { return vec2f(0); } // газа здесь почти нет
  // За шаг газ клетки не отдаст и не примет больше, чем ему нужно, чтобы сравняться с поверхностью.
  let h = min(rubs(t, seen[i].x, density, c, k, g), 0.15 * all * c / (world.size * world.size * world.dt));
  return vec2f(h, h / max(density * c, 0.0001));
}
// Газ у стенок: греет их или остужает. Стенка холоднее – пар оседает плёнкой, теплее – плёнка сохнет.
fn gasAt(c: vec3u, i: u32) {
  var m = cells[i].body; let n = molesOf(&m); let area = world.size * world.size;
  if (n <= 0 || label(i) < 0) { return; }
  let own = max(m.kg[MAIN], 0f) / world.kind[MAIN].molar / n; let p = absolute(press[i]); let g = length(pull((vec3f(c) + 0.5) * world.size));
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i || !solid(j)) { continue; }
    let t = seen[j].x; let by = touch(i, t, g);
    heatOver(j, BODY, i, BODY, by.x * (t - seen[i].x) * area * world.dt);
    let out = clamp(leaving(MAIN, t, p, own, 1f, by.y) * area * world.dt, -0.03 * max(m.kg[MAIN], 0f), max(cells[i].film.kg[MAIN], 0f) / 6);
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
  if (me == AIR) { gasAt(c, i); return; }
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
  // Горячее точки кипения жидкость надолго не бывает: лишнее тепло делает пар, где бы она ни была. В холодной пар гаснет.
  // Пузырь растёт и гаснет не мгновенно, а примерно за двадцатую секунды.
  let ts = boiling(MAIN, room[i].y); var over = (t - ts) * m * world.kind[MAIN].heatLiquid / latent(MAIN, ts) * min(dt / 0.05, 1f);
  var gas = cells[i].body;
  // Холодный пузырь с воздухом гаснет не весь: пара в нём остаётся столько, сколько вода держит при своей температуре.
  if (over < 0) {
    let y = min(vapour(MAIN, t) / max(room[i].y, 1f), 0.99); let have = max(gas.kg[MAIN], 0f); let molar = world.kind[MAIN].molar;
    let fits = (molesOf(&gas) * molar - have) * y / (1 - y); over = clamp((fits - have) * min(dt / 0.05, 1f), over, -over);
  }
  else {
    // Пузырь раздвигает воду, а у неё есть вес: быстрее скорости Рэлея (1917) он не растёт. В пустоте предел – именно это.
    let full = vapour(MAIN, t); let grows = sqrt(0.667 * max(full - room[i].y, 0f) / world.kind[MAIN].density);
    over = min(over, s * s * grows * dt * full * world.kind[MAIN].molar / (MOLAR_GAS * t));
  }
  let boils = clamp(over, -0.9 * max(gas.kg[MAIN], 0f), 0.3 * m);
  let made = carry(i, DENSE, i, BODY, MAIN, boils);
  if (made != 0) { heatOver(i, DENSE, i, BODY, made * gasHeat(MAIN, select(gasWarmth(&gas, 0f), ts, made > 0))); }
  if (face == i) { return; }
  // С поверхности: каждое вещество в долю своих молекул.
  var air = cells[face].body; let n = max(molesOf(&air), 1e-30); let above = absolute(press[face]); var all = 0f;
  let by = touch(face, t, length(pull((vec3f(c) + 0.5) * s)));
  heatOver(i, DENSE, face, BODY, by.x * (t - seen[face].x) * s * s * dt);
  for (var k = 0u; k < world.kinds; k++) { all += held(i, k) / world.kind[k].molar; }
  for (var k = 0u; k < world.kinds; k++) {
    let have = held(i, k);
    if (have <= 0) { continue; }
    var out = leaving(k, t, above, max(air.kg[k], 0f) / world.kind[k].molar / n, have / world.kind[k].molar / all, by.y) * s * s * dt;
    if (out > 0) { out = min(out, 0.3 * have); }
    // Одну клетку воздуха могут делить несколько клеток воды: каждая берёт не больше своей доли.
    out = max(out, -0.12 * max(air.kg[k], 0f));
    let kg = carry(i, DENSE, face, BODY, k, out);
    if (kg != 0) { heatOver(i, DENSE, face, BODY, kg * gasHeat(k, select(seen[face].x, t, kg > 0))); }
  }
}
