// Каждая грань: стенка, поверхность или середина жидкости. Здесь же – сколько прибывает в клетку.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;   // лёгкость граней, приток
// Наполненность вокруг клетки. По одной клетке мерить нельзя: в ней восемь случайных частиц, и уровень дрожит.
fn level(c: vec3u) -> f32 {
  var sum = 0f; var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o;
    if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; }
    let j = node(vec3u(q));
    if (before[j].w == SOLID) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    sum += w * min(flow[j].w, 1f); n += w;
  }
  return sum / max(n, 1f);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride(); let me = before[i].w;
  var e = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    if (me == SOLID || c[a] == 0u) { continue; }
    let j = i - st[a]; let other = before[j].w;
    if (other == SOLID) { continue; }
    e[a] = 1f; var b = c; b[a] -= 1u;
    if (me == LIQUID && other != LIQUID) { e[a] = 1 / surface(level(c), level(b)); }
    if (me != LIQUID && other == LIQUID) { e[a] = 1 / surface(level(b), level(c)); }
  }
  ease[i] = vec4f(e, 0);
}
