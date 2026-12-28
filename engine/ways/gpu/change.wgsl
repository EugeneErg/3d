// Обмен между соседями и превращение. Пишет только в книгу.
fn solid(j: u32) -> bool { return before[j].w == SOLID && room[j].x == 1; }
fn poured(j: u32) -> Mix { var m: Mix; for (var k = 0u; k < world.kinds; k++) { m.kg[k] = held(j, k); } m.heat = held(j, HEAT); return m; }
fn wet(j: u32) -> bool { if (before[j].w != LIQUID) { return false; } var m = poured(j); return massOf(&m) > 0.01 * world.whole / world.rest; }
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
  let h = rubs(t, seen[i].x, density, c, k, g); let most = 0.15 * all * c / (world.size * world.size);
  return vec2f(min(h, most / world.warming), min(h, most / world.lapse) / max(density * c, 0.0001));
}
// Газ у стенок: греет их или остужает. Стенка холоднее – пар оседает плёнкой, теплее – плёнка сохнет.
fn gasAt(c: vec3u, i: u32) {
  var m = cells[i].body; let n = molesOf(&m); let area = world.size * world.size;
  if (n <= 0 || label(i) < 0) { return; }
  let p = absolute(press[i]); let g = length(pull((vec3f(c) + 0.5) * world.size));
  var film = cells[i].film; let some = massOf(&film) > 0; let part = shares(&film);
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i || !solid(j)) { continue; }
    let t = seen[j].x; let by = touch(i, t, g);
    heatOver(j, BODY, i, BODY, by.x * (t - seen[i].x) * area * world.warming);
    for (var q = 0u; q < world.kinds; q++) {
      let has = max(m.kg[q], 0f); let lies = max(film.kg[q], 0f);
      if (has + lies <= 0) { continue; }
      // В готовой плёнке вещество держит его доля, первая капля – чистая.
      let own = has / world.kind[q].molar / n; let holds = select(1f, part[q], some && part[q] > 0);
      let out = clamp(leaving(q, t, p, own, holds, by.y) * area * world.lapse, -0.03 * has, lies / 6);
      let kg = carry(i, FILM, i, BODY, q, out);
      if (kg == 0) { continue; }
      // Пар уносит всё своё тепло. Плёнка отдаёт столько, сколько в ней было, остальное – стенка.
      let steam = kg * gasHeat(q, select(seen[i].x, t, kg > 0));
      let water = kg * denseHeat(q, max(t, world.kind[q].melts));
      heatOver(i, FILM, i, BODY, water); heatOver(j, BODY, i, BODY, steam - water);
    }
  }
}
fn wall(c: vec3u, i: u32) {
  let s = world.size; let mine = conductsOf(i); let thick = room[i].w;
  if (room[i].y > 0) { leave(i, BODY, HEAT, -room[i].y * s * s * world.warming); }
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); let border = j == i || (k > 2u && c[k - 3u] + 1u >= world.cells[k - 3u]);
    // Снаружи воздух комнаты и излучение вместе: около 10 Вт/(м²·К), из опыта. В пустоте этого нет.
    if (border) { leave(i, BODY, HEAT, select(0f, 10f, world.outside > 0) * (seen[i].x - world.outsideWarmth) * s * s * world.warming); }
    else if (k > 2u && solid(j)) {
      // Вдоль стенки тепло идёт сквозь её толщину, а не сквозь всю клетку.
      let w = 2 / (1 / (mine * thick) + 1 / (conductsOf(j) * room[j].w));
      heatOver(i, BODY, j, BODY, w * (seen[i].x - seen[j].x) * world.warming);
    }
  }
}
// Рёбра твёрдого куска и тонкая корка полклетки не занимают, и сетка зовёт такую клетку воздухом. Но тепло через них идёт:
// от стенки и от соседей, площадью по тому, сколько клетки занято. Брызги жидкости так пока не греются.
fn sticksOut(j: u32) -> bool { if (before[j].w != AIR) { return false; } var m = poured(j); return massOf(&m) > 0.01 * world.whole / world.rest && firm(&m, denseWarmth(&m)) > 0; }
fn edge(c: vec3u, i: u32) {
  if (world.warm == 0 || !sticksOut(i)) { return; }
  let s = world.size; var m = poured(i); let t = denseWarmth(&m); let has = blend(&m, t); let part = min(bulkOf(&m, t) / (s * s * s), 1f);
  // Больше доли своей теплоёмкости за шаг через одну грань не пройдёт.
  let most = massOf(&m) * has.heat / (8 * world.warming);
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k); if (j == i) { continue; }
    var h = 0f; var u = 0f; let wall = solid(j);
    if (wall) { u = seen[j].x; h = through(2 * has.conducts / s, conductsOf(j), room[j].w); }
    else if (wet(j) || (k > 2u && sticksOut(j))) { var m2 = poured(j); u = denseWarmth(&m2); h = 2 / s / (1 / has.conducts + 1 / blend(&m2, u).conducts); }
    if (h == 0) { continue; }
    let n = fair(min(h * s * s * part, most) * (u - t) * world.warming / world.joule, i + j); enters(i, k, true, n);
    if (wall) { post(j, BODY, HEAT, -n); } else { enters(j, (k + 3u) % 6u, true, -n); }
  }
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w; let s = world.size; let dt = world.lapse;
  if (me == AIR) { gasAt(c, i); edge(c, i); return; }
  if (solid(i)) { wall(c, i); return; }
  if (!wet(i)) { return; }
  let t = seen[i].x; let p = absolute(press[i]); var mix_ = poured(i); let m = massOf(&mix_);
  var x = solution(&mix_, t); let has = blend(&mix_, t);
  // Жидкость накрыла плёнку: та вливается в неё со своим теплом.
  var film = cells[i].film;
  if (massOf(&film) > 0) {
    for (var k = 0u; k < world.kinds; k++) { if (cells[i].film.kg[k] != 0) { carry(i, FILM, i, DENSE, k, cells[i].film.kg[k]); } }
    heatOver(i, FILM, i, DENSE, cells[i].film.heat);
  }
  // Больше доли своей теплоёмкости за шаг через одну грань не пройдёт: у последних капель на горячей плите её почти нет.
  let most = m * has.heat / (8 * world.warming);
  var face = i;
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i) { continue; }
    if (k > 2u && wet(j)) {
      var m2 = poured(j); let u = seen[j].x; let his = blend(&m2, u);
      // Две половины клеток подряд: у границы твёрдого и жидкого проводимости разные.
      var w = 2 * has.conducts * his.conducts / (has.conducts + his.conducts) / s;
      // Жидкость у твёрдого ходит сама, как и у стенки: закон один.
      if (has.firm <= PACKED && his.firm > PACKED) { w = through(contact(u, t, p, length(pull((vec3f(c) + 0.5) * s)), has, simmer(&x, p)), his.conducts, s); }
      if (has.firm > PACKED && his.firm <= PACKED) { var x2 = solution(&m2, u); w = through(contact(t, u, p, length(pull((vec3f(c) + 0.5) * s)), his, simmer(&x2, p)), has.conducts, s); }
      let n = fair(min(w * s * s, min(most, massOf(&m2) * his.heat / (8 * world.warming))) * (t - u) * world.warming / world.joule, i + j); enters(i, k, has.firm > 0, -n); enters(j, k - 3u, his.firm > 0, n);
    }
    if (solid(j)) {
      let g = length(pull((vec3f(c) + 0.5) * s));
      let n = fair(min(through(contact(seen[j].x, t, p, g, has, simmer(&x, p)), conductsOf(j), room[j].w) * s * s, most) * (seen[j].x - t) * world.warming / world.joule, i + j);
      post(j, BODY, HEAT, -n); enters(i, k, has.firm > 0, n);
    }
    if (gassy(before[j].w) && face == i) { face = j; }
  }
  // Горячее точки кипения жидкость надолго не бывает: лишнее тепло делает пар, где бы она ни была. В холодной пар гаснет.
  // Пузырь растёт и гаснет не мгновенно, а примерно за двадцатую секунды.
  let deep = room[i].y; let b = simmer(&x, deep); let ts = b.at; let over = (t - ts) * m * has.heat / b.heat * min(dt / 0.05, 1f);
  var gas = cells[i].body; var fog = cells[i].grain;
  if (over > 0 && has.firm > PACKED) {} // в твёрдом пузырю не вырасти
  else if (over > 0) {
    // Пузырь раздвигает воду, а у неё есть вес: быстрее скорости Рэлея (1917) он не растёт. В пустоте предел – именно это.
    var full = 0f; for (var k = 0u; k < world.kinds; k++) { if (x[k] > 0) { full += x[k] * vapour(k, t); } }
    let grows = sqrt(0.667 * max(full - deep, 0f) / has.density); let most = min(over, s * s * grows * dt * full * b.molar / (MOLAR_GAS * t));
    for (var k = 0u; k < world.kinds; k++) {
      let made = carry(i, DENSE, i, BODY, k, min(most * b.vapour[k], 0.3 * mix_.kg[k]));
      if (made != 0) { heatOver(i, DENSE, i, BODY, made * gasHeat(k, ts)); }
    }
  } else if (massOf(&gas) > 0) {
    // Холодный пузырь с воздухом гаснет не весь: пара в нём остаётся столько, сколько вода держит при своей температуре.
    let warm = gasWarmth(&gas, &fog); let n = molesOf(&gas);
    for (var k = 0u; k < world.kinds; k++) {
      let have = max(gas.kg[k], 0f); let molar = world.kind[k].molar; let y = select(1f, x[k], x[k] > 0) * vapour(k, t) / max(deep, 1f);
      if (y >= 1 || (have <= 0 && x[k] <= 0)) { continue; } // при таком тепле это вещество всё газ: воздух в воде не гаснет
      // Чего в воде нет, то из неё и не выйдет: может только осесть.
      let fits = (n - have / molar) * molar * y / (1 - y); var out = clamp((fits - have) * min(dt / 0.05, 1f), over, -over);
      out = clamp(out, -0.9 * have, 0.3 * max(mix_.kg[k], 0f));
      let made = carry(i, DENSE, i, BODY, k, out);
      if (made != 0) { heatOver(i, DENSE, i, BODY, made * gasHeat(k, select(warm, ts, made > 0))); }
    }
  }
  if (face == i) { return; }
  // С поверхности: каждое вещество в долю своих молекул.
  var air = cells[face].body; let n = max(molesOf(&air), 1e-30); let above = absolute(press[face]);
  let by = touch(face, t, length(pull((vec3f(c) + 0.5) * s)));
  heatOver(i, DENSE, face, BODY, by.x * (t - seen[face].x) * s * s * world.warming);
  for (var k = 0u; k < world.kinds; k++) {
    let have = held(i, k);
    if (have <= 0) { continue; }
    var out = leaving(k, t, above, max(air.kg[k], 0f) / world.kind[k].molar / n, select(x[k], 1f, x[k] <= 0), by.y) * s * s * dt;
    if (out > 0) { out = min(out, 0.3 * have); }
    // Одну клетку воздуха могут делить несколько клеток воды: каждая берёт не больше своей доли.
    out = max(out, -0.12 * max(air.kg[k], 0f));
    let kg = carry(i, DENSE, face, BODY, k, out);
    if (kg != 0) { heatOver(i, DENSE, face, BODY, kg * gasHeat(k, select(seen[face].x, t, kg > 0))); }
  }
}
