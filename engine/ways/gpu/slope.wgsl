// Слой, четвёртое: уклон энергии толкает частицу, а она отдаёт толчок сетке в том же шаге, до трения и до того, как сдвинется. Опоздай он на шаг – слой раскачивался бы, как качели не в такт.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p])) { return; } var m = mixes[p]; if (massOf(&m) <= 0 || m.apart > 0 || m.jet > 0) { return; }
  let x = place[p].xyz; let f = footing(x); if (all(f.s == vec3i(0))) { return; } var push = vec3f(0);
  if (!bodily(node(f.at))) {
    let u = from_(x, f); let b = spreadOf(u.x); let d = spreadOf(u.y); let bb = leanOf(u.x); let dd = leanOf(u.y); let r = axesOf(f.s); var g = vec2f(0);
    for (var k = 0; k < 9; k++) { g += slab[node(vec3u(aside(f.at, f.s, k)))].z * vec2f(bb[k % 3] * d[k / 3], b[k % 3] * dd[k / 3]); }
    let most = -dot(pull(x), vec3f(f.s)) * world.dt; push[r.x] = most * g.x; push[r.y] = most * g.y;
  }
  // Долю в массе грани вносят и те, кого не толкают.
  let mass = massOf(&m) * world.rest / world.whole;
  for (var c = 0u; c < 3u; c++) { let s = spot(x, c); for (var k = 0u; k < 8u; k++) { let o = corner(k); let w = mass * share(o, s.part); let i = node(s.base + o) * PILE; put(i + SHED + c, w * push[c]); put(i + LOAD + c, w); } }
}
