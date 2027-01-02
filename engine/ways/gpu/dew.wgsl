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
fn dew(c: vec3u, i: u32) {
  var m = cells[i].body; let n = molesOf(&m); let area = world.size * world.size;
  if (n <= 0 || label(i) < 0) { return; }
  let p = absolute(press[i]); let g = length(pull((vec3f(c) + 0.5) * world.size));
  // Сухие крупинки на стенке воду не разбавляют: они не растворились.
  var film = cells[i].film; for (var q = 0u; q < world.kinds; q++) { if (world.kind[q].speck > 0) { film.kg[q] = 0; } } let some = massOf(&film) > 0; let part = shares(&film);
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i || !solid(j)) { continue; }
    let t = seen[j].x; let by = touch(i, t, g);
    heatOver(j, BODY, i, BODY, by.x * (t - seen[i].x) * area * world.warming);
    chill(i, &m, t, seen[i].x, by.x);
    for (var q = 0u; q < world.kinds; q++) {
      if (world.kind[q].speck > 0) { continue; } let has = max(m.kg[q], 0f); let lies = max(film.kg[q], 0f);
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
