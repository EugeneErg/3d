@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let st = stride();
  if (before[i].w != LIQUID) { press[i] = 0; return; }
  var d = 0f; var inner = true;
  for (var a = 0u; a < 3u; a++) {
    let up = i + st[a];
    if (ease[up][a] > 0) { d += flow[up][a]; }
    if (ease[i][a] > 0) { d -= flow[i][a]; }
    inner = inner && before[up].w == LIQUID && c[a] > 0u && before[i - min(st[a], i)].w == LIQUID;
  }
  ease[i].w = d - crowding(flow[i].w, inner, world.size, world.dt);
}
