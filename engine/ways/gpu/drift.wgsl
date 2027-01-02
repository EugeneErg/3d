// Ветер несёт сам себя (Stam, 1999), лёгкое поднимается, тяжёлое опускается.
fn at(x: vec3f, a: u32) -> f32 {
  let s = spot(x, a); var v = 0f;
  for (var k = 0u; k < 8u; k++) { let o = corner(k); v += share(o, s.part) * wind[node(s.base + o)][a]; }
  return v;
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); var v = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    if (c[a] == 0u) { continue; }
    if (a == 1u && wall(i) && before[i - stride().y].w == AIR) { v.y = chink(c - vec3u(0u, 1u, 0u)); continue; }
    if (wall(i) || wall(i - stride()[a])) { continue; }
    let j = i - stride()[a];
    if (liquid(i) || liquid(j)) { v[a] = flow[i][a]; continue; }
    if (before[i].w == OUTSIDE && before[j].w == OUTSIDE) { v[a] = world.wind[a]; continue; }
    var x = (vec3f(c) + 0.5) * world.size; x[a] -= 0.5 * world.size;
    let here = vec3f(at(x, 0u), at(x, 1u), at(x, 2u));
    // Середина пути точнее его начала.
    let mid = x - 0.5 * world.lapse * here; let back = x - world.lapse * vec3f(at(mid, 0u), at(mid, 1u), at(mid, 2u));
    let one = max(lift[i].y, 1e-4); let two = max(lift[j].y, 1e-4); let mean = 0.5 * (one + two);
    var y = (vec3f(c) + 0.5) * world.size; var z = y; z[a] -= world.size;
    v[a] = at(back, a) + (height(z) - height(y)) / world.size * (1 - calm() / mean) * world.lapse;
  }
  gale[i] = vec4f(v, 0);
}
