// Плёнка сползает по стенке туда, куда тянет, и сливается с соседней, если та толще.
// Где верх, а где бок, решает только тяжесть и то, с какой стороны стенка. Скорости подобраны: уйдут вместе с вязкостью.
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
fn thick(i: u32) -> f32 { return max(cells[i].film.kg[MAIN], 0f) / (world.whole / world.rest); }
fn solid(j: u32) -> bool { return before[j].w == SOLID && room[j].x == 1; }
// Есть ли стенка и рядом с соседней клеткой: по воздуху плёнка не ползёт.
fn wall(c: vec3u, a: u32, s: f32) -> bool {
  var n = vec3i(c); n[a] += i32(s);
  for (var k = 0u; k < 6u; k++) {
    if (k % 3u == a) { continue; }
    var w = n; w[k % 3u] += select(-1, 1, k > 2u);
    if (any(w < vec3i(0)) || any(w >= vec3i(world.cells))) { continue; }
    if (solid(node(vec3u(w)))) { return true; }
  }
  return false;
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let mine = thick(i);
  if (before[i].w != AIR || mine <= 0) { return; }
  let g = pull((vec3f(c) + 0.5) * world.size); var best = i; var part = 0f;
  for (var k = 0u; k < 6u; k++) {
    let a = k % 3u; let s = select(-1f, 1f, k > 2u); let q = i32(c[a]) + i32(s);
    if (q < 0 || q >= i32(world.cells[a])) { continue; }
    let j = select(i - stride()[a], i + stride()[a], k > 2u);
    if (before[j].w == SOLID || before[j].w == OUTSIDE || !wall(c, a, s)) { continue; }
    let other = thick(j); var want = 0f;
    if (other > mine) { want = 0.06 * min((other - mine) / (mine + 0.001), 1f); }
    want += clamp(g[a] * s * 0.008, 0f, 0.08);
    if (want > part) { part = want; best = j; }
  }
  if (part <= 0) { return; }
  for (var k = 0u; k < world.kinds; k++) { if (cells[i].film.kg[k] != 0) { carry(i, FILM, best, FILM, k, cells[i].film.kg[k] * part); } }
  carry(i, FILM, best, FILM, HEAT, cells[i].film.heat * part);
}
