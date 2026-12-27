// Роса сползает по стенке туда, куда тянет, и сливается с соседней каплей, если та крупнее.
// Где верх, а где бок, решает только тяжесть и то, с какой стороны стенка.
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let mine = -room[i].z;
  if (before[i].w != AIR || mine <= 0) { return; }
  let g = pull((vec3f(c) + 0.5) * world.size); var goal = 0f; var best = i; var part = 0f;
  for (var k = 0u; k < 6u; k++) {
    let a = k % 3u; let s = select(-1f, 1f, k > 2u); let q = i32(c[a]) + i32(s);
    if (q < 0 || q >= i32(world.cells[a])) { continue; }
    let j = select(i - stride()[a], i + stride()[a], k > 2u);
    if (before[j].w != AIR || !cold(c, a, s)) { continue; }
    // Крупная сосед притягивает мелкую: общая поверхность становится меньше. Тяжесть тащит вдоль стенки.
    let other = -room[j].z; var want = 0f;
    if (other > mine) { want = 0.06 * min((other - mine) / (mine + 0.001), 1f); }
    want += clamp(g[a] * s * 0.008, 0f, 0.08);
    if (want > part) { part = want; best = j; }
  }
  if (part <= 0) { return; }
  let out = mine * part;
  room[i].z += out; atomicAdd(&pile[best * 24u + 14u], i32(out * 1048576f));
}
// Есть ли холодная стенка рядом и у соседней клетки: по воздуху роса не ползёт.
fn cold(c: vec3u, a: u32, s: f32) -> bool {
  var n = vec3i(c); n[a] += i32(s);
  for (var k = 0u; k < 6u; k++) {
    if (k % 3u == a) { continue; }
    var w = n; w[k % 3u] += select(-1, 1, k > 2u);
    if (any(w < vec3i(0)) || any(w >= vec3i(world.cells))) { return true; }
    let j = node(vec3u(w)); if (before[j].w == SOLID && room[j].w == 0) { return true; }
  }
  return false;
}
