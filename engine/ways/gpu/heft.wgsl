// Частицы складывают в корень куска массу, импульс, момент и то, как масса разнесена.
fn put(r: u32, k: u32, v: f32, p: u32) { atomicAdd(&clump[body(r, k)], evened(v, p + k)); }
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); var m = mixes[p]; let kg = massOf(&m) / world.whole * world.rest; let x = place[p].xyz / world.size - origin(r);
  let v = vec3f(motion[p * 3u].x, motion[p * 3u + 1u].x, motion[p * 3u + 2u].x) * world.dt / world.size; 
  // Частица – кубик в полклетки и вертится вместе с куском: без этого кусок терял бы вращение каждый шаг.
  let own = 0.5 * vec3f(motion[p * 3u + 2u].z - motion[p * 3u + 1u].w, motion[p * 3u].w - motion[p * 3u + 2u].y, motion[p * 3u + 1u].y - motion[p * 3u].z) * world.dt / 24;
  let l = cross(x, v) + own; let c = cellOf(place[p].xyz);
  // Случай каждый шаг новый. Масса у частиц одна и та же, и с прежним случаем её ошибка тоже повторялась: кусок понемногу раскручивался.
  let luck_ = p ^ bitcast<u32>(place[p].x + place[p].y + place[p].z);
  put(r, MASS, kg * masses(), luck_);
  for (var a = 0u; a < 3u; a++) {
    put(r, PLACE + a, kg * x[a] * masses(), luck_); put(r, PUSH + a, kg * v[a] * speeds(), luck_); put(r, TURN + a, kg * l[a] * turns(), luck_);
    put(r, SPREAD + a, kg * x[a] * x[a] * spreads(), luck_); put(r, SPREAD + 3u + a, kg * x[a] * x[(a + 1u) % 3u] * spreads(), luck_);
  }
  put(r, BULK, shareOf(&m, denseWarmth(&m)) * masses(), luck_);
  if (m.grown == 2 && walls(c) > 0) { atomicAdd(&clump[body(r, STUCK)], 1); }
}
