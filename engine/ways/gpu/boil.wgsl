// Горячее точки кипения жидкость надолго не бывает: лишнее тепло делает пар, где бы она ни была. В холодной пар гаснет.
// Растёт не быстрее, чем раздвигает воду (Рэлей), гаснет не быстрее, чем уходит тепло сквозь его поверхность: вода вокруг всплывающего пузыря всё время новая (Higbie, 1935).
// За сколько секунд сгустится пузырь поперечником d в воде, что холоднее его на less: m·L / (h·S·less) = ρ·L·d / (6·h·less), h = 2·√(k·ρc·v/πd).
fn fades(m: Blend, b: Boil, deep: f32, less: f32, g: vec3f) -> f32 {
  let d = bubble(g); let h = 2 * sqrt(m.conducts * m.density * m.heat * length(rise(g)) / (3.14159 * d)); return deep * b.molar / (MOLAR_GAS * b.at) * b.heat * d / (6 * max(h, 2 * m.conducts / d) * max(less, 0.01));
}
fn boil(i: u32, me: ptr<function, Lump>, x: ptr<function, array<f32, 8>>) {
  let deep = room[i].y; let b = simmer(x, deep); let ts = b.at; let quick = select(min(world.lapse / fades((*me).has, b, max(deep, 1f), ts - (*me).t, pull((vec3f(cellAt(i)) + 0.5) * world.size)), 1f), 1f, (*me).t > ts); let over = ((*me).t - ts) * (*me).heat / b.heat * quick;
  var gas = cells[i].body; var fog = cells[i].grain;
  if (over > 0 && (*me).has.firm > PACKED) {} // в твёрдом пузырю не вырасти
  else if (over > 0) {
    // Пузырь раздвигает воду, а у неё есть вес: быстрее скорости Рэлея (1917) он не растёт. В пустоте предел – именно это.
    var full = 0f; for (var k = 0u; k < world.kinds; k++) { if ((*x)[k] > 0) { full += (*x)[k] * vapour(k, (*me).t); } }
    let grows = sqrt(0.667 * max(full - deep, 0f) / (*me).has.density); let most = min(over, world.size * world.size * grows * world.lapse * full * b.molar / (MOLAR_GAS * (*me).t));
    for (var k = 0u; k < world.kinds; k++) {
      let made = carry((*me).at, DENSE, i, BODY, k, min(most * b.vapour[k], 0.3 * (*me).mix.kg[k]));
      if (made != 0) { heatOver((*me).at, DENSE, i, BODY, made * gasHeat(k, ts)); }
    }
  } else if (massOf(&gas) > 0) {
    // Холодный пузырь с воздухом гаснет не весь: пара в нём остаётся столько, сколько вода держит при своей температуре.
    let warm = gasWarmth(&gas, &fog); let n = molesOf(&gas);
    for (var k = 0u; k < world.kinds; k++) {
      let have = max(gas.kg[k], 0f); let molar = world.kind[k].molar; let y = select(1f, (*x)[k], (*x)[k] > 0) * vapour(k, (*me).t) / max(deep, 1f);
      if (y >= 1 || (have <= 0 && (*x)[k] <= 0)) { continue; } // при таком тепле это вещество всё газ: воздух в воде не гаснет
      // Чего в воде нет, то из неё и не выйдет: может только осесть.
      let fits = (n - have / molar) * molar * y / (1 - y); var out = clamp((fits - have) * quick, over, -over);
      out = clamp(out, -0.9 * have, 0.3 * max((*me).mix.kg[k], 0f));
      let made = carry((*me).at, DENSE, i, BODY, k, out);
      if (made != 0) { heatOver((*me).at, DENSE, i, BODY, made * gasHeat(k, select(warm, ts, made > 0))); }
    }
  }
}
