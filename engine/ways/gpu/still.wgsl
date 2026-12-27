const SUMS = 8u; const WIDE = 512f; // крупнее, чем в книге: сумма по всему объёму
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (before[i].w == SOLID) { return; }
  let who = owner(c, i); let v = space(i); let u = WIDE;
  if (who == 0) {
    // Соединённый с комнатой газ и есть воздух комнаты: разницу записываем наружу.
    let m = breath(v);
    for (var k = 0u; k < world.kinds; k++) { let d = cells[i].body.kg[k] - m.kg[k]; if (d != 0) { leave(i, BODY, k, d); } }
    leave(i, BODY, HEAT, cells[i].body.heat - m.heat);
  }
  if (who > 0) {
    let r = u32(who - 1); let part = v / max(sum(r, VOLUME), 0.001); let s = r * 24u + SUMS;
    for (var k = 0u; k < world.kinds; k++) { cells[i].body.kg[k] = f32(atomicLoad(&pile[s + k])) * kgUnit() * u * part; }
    cells[i].body.heat = f32(atomicLoad(&pile[s + HEAT])) * world.joule * u * part;
  }
}
