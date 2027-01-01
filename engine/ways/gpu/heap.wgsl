// Слой, первое: частицы ложатся в столбики.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p])) { return; } var m = mixes[p]; if (massOf(&m) <= 0 || m.apart > 0 || m.jet > 0) { return; }
  let x = place[p].xyz; let f = footing(x); if (all(f.s == vec3i(0))) { return; } let u = from_(x, f); let b = spreadOf(u.x); let d = spreadOf(u.y);
  let all_ = massOf(&m); var draws = 0f; for (var k = 0u; k < world.kinds; k++) { draws += max(m.kg[k], 0f) / all_ * world.kind[k].draws; }
  // Край набирается за один слой частиц: тоньше него воды не бывает.
  let rim = draws * world.rest / (blend(&m, denseWarmth(&m)).density * max(dot(pull(x), vec3f(f.s)), 1e-6) * world.size * world.size);
  for (var k = 0; k < 9; k++) { let w = m.part * b[k % 3] * d[k / 3]; let i = node(vec3u(aside(f.at, f.s, k))) * PILE; put(i + LIQUIDS, w); put(i + ROOMS, w * rim); }
}
