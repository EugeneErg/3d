// Книга применяет переводы к клеткам. Кроме неё, содержимое клеток трогает только share: делит газ внутри одного объёма поровну. Последний узел сетки – всё, что снаружи.
fn due(i: u32, slot: u32) -> f32 {
  let n = atomicExchange(&book[i * PAGE + slot], 0);
  return f32(n);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let out = i == outsideNode();
  if ((atomicLoad(&book[i * PAGE + TOUCHED]) & 1) == 0) { return; }
  atomicAnd(&book[i * PAGE + TOUCHED], 2);
  for (var k = 0u; k < world.kinds; k++) {
    if (out) { cells[i].body.kg[k] += (due(i, HELD + k) + 1024 * due(i, DENSE + k)) * kgUnit() * f32(COARSE); continue; }
    cells[i].body.kg[k] += due(i, BODY + k) * kgUnit();
    cells[i].film.kg[k] += due(i, FILM + k) * kgUnit();
    cells[i].grain.kg[k] += due(i, GRAIN + k) * kgUnit();
  }
  if (out) { cells[i].body.heat += (due(i, HELD + HEAT) + 1024 * due(i, DENSE + HEAT)) * world.joule * f32(COARSE); return; }
  cells[i].body.heat += due(i, BODY + HEAT) * world.joule;
  cells[i].film.heat += due(i, FILM + HEAT) * world.joule;
  cells[i].grain.heat += due(i, GRAIN + HEAT) * world.joule;
}
