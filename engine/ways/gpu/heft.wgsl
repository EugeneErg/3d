// Частицы складывают в корень куска массу, импульс, момент и то, как масса разнесена.
fn put(r: u32, k: u32, v: f32, p: u32) { atomicAdd(&clump[slot(r, k)], even_(v, p + k)); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); var m = mixes[p]; let kg = massOf(&m) / world.whole * world.rest; let x = place[p].xyz / world.size - origin(r);
  let v = vec3f(motion[p * 3u].x, motion[p * 3u + 1u].x, motion[p * 3u + 2u].x) * world.dt / world.size; let l = cross(x, v); let c = cellOf(place[p].xyz);
  put(r, MASS, kg * MASSES, p);
  for (var a = 0u; a < 3u; a++) {
    put(r, PLACE + a, kg * x[a] * MASSES, p); put(r, PUSH + a, kg * v[a] * SPEEDS, p); put(r, TURN + a, kg * l[a] * TURNS, p);
    put(r, SPREAD + a, kg * x[a] * x[a] * SPREADS, p); put(r, SPREAD + 3u + a, kg * x[a] * x[(a + 1u) % 3u] * SPREADS, p);
  }
  // Примёрзло: рядом стенка холоднее, чем плавится сама частица.
  var most = 0u; for (var k = 1u; k < world.kinds; k++) { if (m.kg[k] > m.kg[most]) { most = k; } }
  for (var a = 0u; a < 3u; a++) { for (var up = 0u; up < 2u; up++) {
    if (up == 0u && c[a] == 0u) { continue; }
    let j = select(node(c) - stride()[a], node(c) + stride()[a], up == 1u);
    if (room[j].x == 1 && seen[j].x < world.kind[most].melts) { atomicAdd(&clump[slot(r, STUCK)], 1); }
  } }
}
