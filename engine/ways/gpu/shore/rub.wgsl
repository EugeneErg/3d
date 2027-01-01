// Трение воды и рука толкают тело: каждую его точку – по её массе.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= points.many) { return; } let m = markOf(p); if (!m.inside || m.bulk <= 0 || mote(hulks[m.r])) { return; } let b = halfway(m.r); let v = b.speed + cross(b.spin, m.x - b.at); let weight = float(m.r, WEIGHT); var by = vec3f(0);
  for (var a = 0u; a < 3u; a++) { by[a] = rubbed(m.x, a) + handed(m.x, v[a], a, weight); }
  pushed(m.r, by * m.bulk * weight * world.dt / world.size, (m.x - b.at) / world.size);
}
