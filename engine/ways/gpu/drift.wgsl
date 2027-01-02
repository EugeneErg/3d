// Ветер несёт сам себя (Stam, 1999), лёгкое поднимается, тяжёлое опускается.
// Скорость там, откуда пришёл воздух, берём по четырём узлам вдоль каждой оси (Кэтмулл и Ром), а не по двум: по двум она каждый шаг усредняется с соседями, и вихри мельче нескольких клеток тают сами собой.
// Больше и меньше, чем у восьми ближних узлов, ответ не бывает – иначе перенос прибавлял бы ветру силы.
fn curve(t: f32) -> vec4f { let q = t * t; let c = q * t; return 0.5 * vec4f(-t + 2 * q - c, 2 - 5 * q + 3 * c, t + 4 * q - 3 * c, c - q); }
fn sharp(x: vec3f, a: u32) -> f32 {
  let s = spot(x, a); let wx = curve(s.part.x); let wy = curve(s.part.y); let wz = curve(s.part.z); var v = 0f; var low = 1e9; var high = -1e9; let top = vec3i(world.cells);
  for (var k = 0; k < 64; k++) { let o = vec3i(k & 3, (k >> 2) & 3, k >> 4); let u = wind[node(vec3u(clamp(vec3i(s.base) + o - 1, vec3i(0), top)))][a]; v += wx[o.x] * wy[o.y] * wz[o.z] * u; if (all(o > vec3i(0)) && all(o < vec3i(3))) { low = min(low, u); high = max(high, u); } }
  return clamp(v, low, high);
}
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
    v[a] = sharp(back, a) + (height(z) - height(y)) / world.size * (1 - calm() / mean) * world.lapse;
  }
  gale[i] = vec4f(v, 0);
}
