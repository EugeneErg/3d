// Частицы применяют переводы своей клетки: каждого вещества – в долю того, сколько его у них есть, нового – поровну по массе.
fn due(i: u32, slot: u32) -> f32 { return f32(atomicLoad(&book[i * PAGE + DENSE + slot])) * unitFor(slot); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count || place[p].y < -500) { return; }
  let i = node(cellOf(place[p].xyz));
  if ((atomicLoad(&book[i * PAGE + TOUCHED]) & 2) == 0) { return; }
  var m = mixes[p]; let mine = massOf(&m);
  if (mine <= 0) { return; }
  var total = 0f;
  for (var k = 0u; k < world.kinds; k++) { total += held(i, k); }
  let part = mine / max(total, mine);
  for (var k = 0u; k < world.kinds; k++) {
    let d = due(i, k); let h = held(i, k);
    if (d != 0) { m.kg[k] = max(m.kg[k] + d * select(part, m.kg[k] / max(h, 1e-30), h > 0), 0f); }
  }
  m.heat += due(i, HEAT) * part;
  mixes[p] = m;
}
