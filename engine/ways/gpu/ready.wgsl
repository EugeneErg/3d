// room = 0: сжатый газ пружинит. room = 1: объёму нужно столько места, сколько просит его давление.
override task = 0;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != AIR || label(i) != i32(i) + 1) { return; }
  let volume = max(sum(i, VOLUME), 0.001);
  if (task == 0) {
    // Давление помнит прошлый шаг и понемногу сходится к состоянию: место измерено по частицам и дрожит.
    let state = (pressureOf(held(i), volume) - world.outside * ATMOSPHERE) / unitOf();
    let q = mix(press[i], state, select(0.02, 1f, vented(i))); let need = volumeOf(held(i), absolute(q));
    keep(i, LAST, q); keep(i, PRESS, q);
    keep(i, WANT, clamp(volume - need, -0.3 * volume, 0.3 * volume) * 0.25 * world.size / world.dt);
  } else { keep(i, PRESS, 0); }
  atomicStore(&pile[i * 24u + INFLUX], 0); atomicStore(&pile[i * 24u + GIVE], 0);
}
