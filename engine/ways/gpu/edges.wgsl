// Каждая грань: стенка, поверхность или середина жидкости. Здесь же – сколько прибывает в клетку.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;   // лёгкость граней, приток
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride(); let me = before[i].w;
  var e = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    if (me == SOLID || c[a] == 0u) { continue; }
    let j = i - st[a]; let other = before[j].w;
    if (other == SOLID) { continue; }
    e[a] = 1f;
    if (me == LIQUID && other != LIQUID) { e[a] = 1 / surface(flow[i].w, flow[j].w); }
    if (me != LIQUID && other == LIQUID) { e[a] = 1 / surface(flow[j].w, flow[i].w); }
  }
  ease[i] = vec4f(e, 0);
}
