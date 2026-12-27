// Кусок пробует сделать шаг: насколько он при этом зашёл бы в стенку.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; let who = piece(p); if (who <= 0) { return; }
  let r = u32(who - 1); let o = origin(r); let at = vector(r, COM); let x = place[p].xyz;
  let to = (o + at + vector(r, SPEED) + turned(x / world.size - o - at, vector(r, SPIN))) * world.size; let t = travel(x, to - x);
  for (var a = 0u; a < 3u; a++) { let deep = (to[a] - t.at[a]) / world.size; if (abs(deep) > 0.0001) { atomicMax(&clump[slot(r, HIT + a * 2u + u32(deep > 0))], i32(min(abs(deep), 4f) * HITS)); } }
}
