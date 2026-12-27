// Сколько места у газа в клетке: своё и над соседними клетками с жидкостью. И какова его плотность.
@group(0) @binding(7) var<storage, read_write> lift: array<vec4f>; // давление ветра, плотность, место, отток
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c);
  if (!gassy(before[i].w)) { lift[i] = vec4f(0); return; }
  var v = space(i);
  for (var k = 0u; k < 6u; k++) {
    let j = beside(c, i, k);
    if (j == i || before[j].w != LIQUID) { continue; }
    var d = c; if (k < 3u) { d[k] -= 1u; } else { d[k - 3u] += 1u; }
    if (host(d, j) == i) { v += space(j); }
  }
  var m = cells[i].body; var fog = cells[i].grain; let s3 = world.size * world.size * world.size;
  // Плотность при одной атмосфере. В клетке, откуда вода только что ушла, газа ещё нет: считаем, что туда войдёт воздух.
  let own = (massOf(&m) + max(massOf(&fog), 0f)) / max(seen[i].y * s3, 1e-20);
  lift[i].y = select(calm(), clamp(own, 0.05, 50f), seen[i].y > 0.02);
  lift[i].z = v;
}
