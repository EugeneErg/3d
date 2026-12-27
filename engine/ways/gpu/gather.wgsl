// Сетка возвращает движение частицам, и они едут. Стенки не пускают.
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count) { return; }
  let x = place[p].xyz; var v = vec3f(0);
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
  let t = travel(x, v * world.dt);
  for (var c = 0u; c < 3u; c++) { if (t.hit[c] != 0u) { motion[p * 3u + c].x = 0; } }
  place[p] = vec4f(t.at, length(v));
}
