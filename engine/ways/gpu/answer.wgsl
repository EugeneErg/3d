override task = 0;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != AIR || label(i) != i32(i) + 1) { return; }
  let push = f32(atomicExchange(&pile[i * 8u + INFLUX], 0)) / FINE;
  let give = f32(atomicExchange(&pile[i * 8u + GIVE], 0)) / FINE;
  let q = kept(i, PRESS); var soft = 0f; var more = 0f;
  if (task == 0) {
    // Место меняется на долю dp/p: закон Бойля.
    soft = sum(i, VOLUME) * unitOf() * world.size / world.dt / max(absolute(kept(i, LAST)), 100f);
    more = -soft * (q - kept(i, LAST));
  } else { more = -kept(i, WANT); }
  if (give + soft > 0.0001) { keep(i, PRESS, q + (push + more) / (give + soft)); }
}
