// Кусок едет целиком. Упёрся – отступает на столько, на сколько зашёл, и дальше в ту сторону не движется.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); let o = origin(r); let at = vector(r, COM); let w = vector(r, SPIN); var v = vector(r, SPEED); var back = vec3f(0);
  for (var a = 0u; a < 3u; a++) {
    let lo = f32(atomicLoad(&clump[slot(r, HIT + a * 2u)])) / HITS; let hi = f32(atomicLoad(&clump[slot(r, HIT + a * 2u + 1u)])) / HITS;
    if (lo > 0 && hi > 0) { continue; }
    back[a] = lo - hi;
  }
  let x = place[p].xyz; let arm = turned(x / world.size - o - at, w); let to = (o + at + v + back + arm) * world.size;
  for (var a = 0u; a < 3u; a++) { if (back[a] * v[a] < 0) { v[a] = 0; } }
  let u = (v + cross(w, arm)) * world.size / world.dt; let s = w / world.dt;
  motion[p * 3u] = vec4f(u.x, 0, -s.z, s.y); motion[p * 3u + 1u] = vec4f(u.y, s.z, 0, -s.x); motion[p * 3u + 2u] = vec4f(u.z, -s.y, s.x, 0);
  place[p] = vec4f(settleAt(travel(x, to - x).at), length(u));
}
