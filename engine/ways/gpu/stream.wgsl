// Скорость сетки в точке. Полка flow – своя у каждого, кто спрашивает.
fn stream(x: vec3f) -> vec3f {
  var v = vec3f(0);
  for (var c = 0u; c < 3u; c++) {
    let s = spot(x, c);
    for (var k = 0u; k < 8u; k++) { let o = corner(k); v[c] += share(o, s.part) * flow[node(s.base + o)][c]; }
  }
  return v;
}
