// С поверхности: каждое вещество в долю своих молекул.
fn dry(c: vec3u, i: u32, me: ptr<function, Lump>, x: ptr<function, array<f32, 8>>) {
  let face = host(c, i); if (face == i) { return; } let s = world.size; let t = (*me).t;
  var air = cells[face].body; let n = max(molesOf(&air), 1e-30); let above = absolute(press[face]);
  let by = touch(face, t, weighs(c));
  heatOver((*me).at, DENSE, face, BODY, by.x * (t - seen[face].x) * s * s * world.warming);
  for (var k = 0u; k < world.kinds; k++) {
    let have = (*me).mix.kg[k];
    if (have <= 0) { continue; }
    var out = leaving(k, t, above, max(air.kg[k], 0f) / world.kind[k].molar / n, select((*x)[k], 1f, (*x)[k] <= 0), by.y) * s * s * world.lapse;
    if (out > 0) { out = min(out, 0.3 * have); }
    // Одну клетку воздуха могут делить несколько клеток воды: каждая берёт не больше своей доли.
    out = max(out, -0.12 * max(air.kg[k], 0f));
    let kg = carry((*me).at, DENSE, face, BODY, k, out);
    if (kg != 0) { heatOver((*me).at, DENSE, face, BODY, kg * gasHeat(k, select(seen[face].x, t, kg > 0))); }
  }
}
