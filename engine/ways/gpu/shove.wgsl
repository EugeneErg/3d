// Что кусок получил от давления, получают его частицы.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || place[p].y < -500 || mixes[p].apart == 0) { return; }
  let r = u32(mixes[p].apart) - 1u; let far = place[p].xyz / world.size - origin(r) - vector(r, COM);
  let v = (vector(r, GIVEN) + cross(vector(r, GIVEN + 3u), far)) * world.size / world.dt; let s = vector(r, GIVEN + 3u) / world.dt;
  for (var a = 0u; a < 3u; a++) { motion[p * 3u + a].x += v[a]; }
  motion[p * 3u] += vec4f(0, 0, -s.z, s.y); motion[p * 3u + 1u] += vec4f(0, s.z, 0, -s.x); motion[p * 3u + 2u] += vec4f(0, -s.y, s.x, 0);
}
