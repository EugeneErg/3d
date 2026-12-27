// Давление толкает жидкость через каждую незакрытую грань.
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> ease: array<vec4f>;
@group(0) @binding(7) var<storage, read_write> press: array<f32>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c > world.cells)) { return; }
  let i = node(c); let st = stride();
  var v = flow[i];
  for (var a = 0u; a < 3u; a++) {
    if (ease[i][a] == 0) { v[a] = 0; continue; }
    let j = i - st[a];
    if (before[i].w == LIQUID || before[j].w == LIQUID) { v[a] -= ease[i][a] * (press[i] - press[j]); }
  }
  flow[i] = v;
}
