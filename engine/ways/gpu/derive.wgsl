// Температура текучего и твёрдого в клетке и сколько места они заняли. И место под мелкими пузырями: оно ничего не весит.
fn tell(i: u32, stands_: bool) -> f32 {
  let l = page(i, stands_); var m = poured(l); var t = 0f; var fills = 0f;
  if (massOf(&m) > 0.01 * world.whole / world.rest) { t = denseWarmth(&m); fills = bulkOf(&m, t) / (world.size * world.size * world.size); }
  atomicStore(&book[l * PAGE + WARMTH], bitcast<i32>(t)); atomicStore(&book[l * PAGE + FILLS], bitcast<i32>(fills));
  return t;
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == SOLID && room[i].x == 1) { var w = cells[i].body; seen[i].x = denseWarmth(&w); return; }
  if (me == SOLID || me == OUTSIDE) { return; }
  var stiff = 0f; if (world.homes.x > 1u) { stiff = tell(i, true); }
  if (me != LIQUID) { if (stiff > 0) { seen[i].x = stiff; } return; } // брызги жидкости так пока не греются
  let t = tell(i, false);
  // Частиц в клетке может и не оказаться: тогда она помнит прежнюю температуру.
  // Видно твёрдое: по этой температуре оно светится. Законам нужна своя для каждого, она в книге.
  if (stiff > 0) { seen[i].x = stiff; } else if (t > 0) { seen[i].x = t; }
  seen[i].z *= 1 - min(room[i].z, 0.8);
}
