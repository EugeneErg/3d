// Сетка возвращает движение частицам, и они едут. Стенки не пускают.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> solid: array<u32>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count) { return; }
  var x = place[p].xyz; var v = vec3f(0);
  for (var c = 0u; c < 3u; c++) {
    let s = spot(x, c);
    var now = 0f; var gain = 0f; var slope = vec3f(0);
    for (var k = 0u; k < 8u; k++) {
      let o = corner(k); let i = node(s.base + o); let u = flow[i][c];
      let w = mix(1 - s.part, s.part, vec3f(o)); let sign = vec3f(o) * 2 - 1;
      now += w.x * w.y * w.z * u; gain += w.x * w.y * w.z * (u - before[i][c]);
      slope += u * sign * vec3f(w.y * w.z, w.x * w.z, w.x * w.y);
    }
    v[c] = mix(now, motion[p * 3u + c].x + gain, world.keep);
    motion[p * 3u + c] = vec4f(v[c], slope / world.size);
  }
  let top = vec3f(world.cells) * world.size; let gap = world.size * 0.02;
  let parts = min(1u + u32(length(v) * world.dt / world.size * 2), 8u);
  let hop = v * world.dt / f32(parts);
  for (var c = 0u; c < 3u; c++) {
    for (var k = 0u; k < parts; k++) {
      let was = x[c]; x[c] += hop[c];
      let out = x[c] < gap || x[c] > top[c] - gap;
      if (out || solid[node(cellOf(x))] != 0u) { x[c] = clamp(was, gap, top[c] - gap); motion[p * 3u + c].x = 0; break; }
    }
  }
  place[p] = vec4f(x, length(v));
}
