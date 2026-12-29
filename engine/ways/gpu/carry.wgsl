// Кусок едет целиком. Если всё же зашёл в стенку – отступает на столько, на сколько зашёл.
@group(0) @binding(7) var<storage, read_write> shape: array<vec4f>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); let o = origin(r); let at = vector(r, COM); let w = vector(r, SPIN); let v = vector(r, SPEED); let next = vector(r, NEXT); var back = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let lo = f32(atomicLoad(&clump[body(r, HIT + a * 2u)])) / HITS; let hi = f32(atomicLoad(&clump[body(r, HIT + a * 2u + 1u)])) / HITS;
    if (lo > 0 && hi > 0) { continue; }
    back[a] = lo - hi;
  }
  let x = place[p].xyz; let arm = turned(x / world.size - o - at, w); let to = (o + at + v + back + arm) * world.size;
  let u = (v + cross(next, arm)) * world.size / world.dt; let s = next / world.dt;
  motion[p * 3u] = vec4f(u.x, 0, -s.z, s.y); motion[p * 3u + 1u] = vec4f(u.y, s.z, 0, -s.x); motion[p * 3u + 2u] = vec4f(u.z, -s.y, s.x, 0);
  mixes[p].apart = select(-f32(who), f32(who), weightOf(who) > 0); // с минусом – мельче клетки: свой кусок помнит, но едет с жидкостью
  shape[p * FACET] = vec4f(turned(shape[p * FACET].xyz, w), shape[p * FACET].w);
  // Тот же поворот, что в turned, накопленный за всю жизнь тела: по нему рисунок вещества едет вместе с телом.
  let q = vec4f(halfOf(w), 1); let was = shape[p * FACET + 2u]; shape[p * FACET + 2u] = normalize(vec4f(q.w * was.xyz + was.w * q.xyz + cross(q.xyz, was.xyz), q.w * was.w - dot(q.xyz, was.xyz)));
  // За край мира тело уходит целиком – когда ушла его середина. До тех пор его край может торчать наружу.
  let gone = room[node(cellOf((o + at + v + back) * world.size))].x == 2;
  place[p] = vec4f(select(travel(x, to - x).at, vec3f(0, GONE, 0), gone), length(u));
}
