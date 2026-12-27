// Температура плотного и насколько клетка легче холодной сплошной жидкости.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == SOLID && room[i].x == 1) { var w = cells[i].body; seen[i].x = denseWarmth(&w); return; }
  if (me != LIQUID) { return; }
  var m: Mix;
  for (var k = 0u; k < world.kinds; k++) { m.kg[k] = held(i, k); }
  m.heat = held(i, HEAT);
  // Частиц в клетке может и не оказаться: тогда она помнит прежнюю температуру.
  if (massOf(&m) > 0.01 * world.whole / world.rest) { seen[i].x = denseWarmth(&m); }
  // Насколько клетка легче налитого: твёрдое всплывает или тонет, тёплое и пузырчатое поднимается. Ноль занят: им отмечено, что плотного нет.
  let b = blend(&m, seen[i].x); let z = clamp(1 - b.density / world.density + b.swells + room[i].z, -0.8, 0.8); seen[i].z = select(z, 0.000001, abs(z) < 0.000001);
}
