override task = 0;
@compute @workgroup_size(8, 4, 4) fn main(@builtin(workgroup_id) w: vec3u, @builtin(local_invocation_id) id: vec3u) {
  let c = tileAt(tileCount() + w.x) + id;
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != AIR || label(i) != i32(i) + 1) { return; }
  let push = f32(atomicExchange(&pile[i * PILE + INFLUX], 0)) / FINE;
  let give = f32(atomicExchange(&pile[i * PILE + GIVE], 0)) / FINE;
  let q = kept(i, PRESS); var soft = 0f; var more = 0f;
  if (task == 0) {
    // Место меняется на долю dp/p: закон Бойля.
    soft = sum(i, VOLUME) * unitOf() * world.size / world.dt / max(absolute(kept(i, LAST)), 100f);
    more = -soft * (q - kept(i, LAST));
  } else { more = -kept(i, WANT); }
  if (give + soft <= 0.0001) { return; }
  // Сдвигая частицы, вода правит свой объём, а большой газ просто подвигается: за его давлением следит состояние.
  // Место под ним меряется целыми клетками и дрожит; требуя точного места, он тряс бы воду вечно.
  let free = select(0f, trusted(sum(i, VOLUME)), task == 1);
  keep(i, PRESS, (q + (push + more) / (give + soft)) * (1 - free));
}
