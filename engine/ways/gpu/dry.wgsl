// С поверхности в газ клетки face: каждое вещество в долю своих молекул. part – какую долю грани занимает поверхность.
fn dry(i: u32, face: u32, part: f32, me: ptr<function, Lump>, x: ptr<function, array<f32, 8>>) {
  let area = part * world.size * world.size; let t = (*me).t;
  var air = cells[face].body; let n = max(molesOf(&air), 1e-30); let above = absolute(press[face]);
  let by = touch(face, t, weighs(cellAt(i)));
  heatOver((*me).at, DENSE, face, BODY, by.x * (t - seen[face].x) * area * world.warming);
  for (var k = 0u; k < world.kinds; k++) {
    let have = (*me).mix.kg[k];
    if (have <= 0) { continue; }
    var out = leaving(k, t, above, max(air.kg[k], 0f) / world.kind[k].molar / n, select((*x)[k], 1f, (*x)[k] <= 0), by.y) * area * world.lapse;
    if (out > 0) { out = min(out, 0.3 * have); }
    // Одну клетку воздуха могут делить несколько клеток воды: каждая берёт не больше своей доли.
    out = max(out, -0.12 * max(air.kg[k], 0f));
    let kg = carry((*me).at, DENSE, face, BODY, k, out);
    if (kg != 0) { heatOver((*me).at, DENSE, face, BODY, kg * gasHeat(k, select(seen[face].x, t, kg > 0))); }
  }
}
