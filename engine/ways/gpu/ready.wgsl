// room = 0: сжатый газ пружинит. room = 1: объёму нужно столько места, сколько просит его давление.
override task = 0;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me != AIR || label(i) != i32(i) + 1) { return; }
  let volume = max(sum(i, VOLUME), 0.001);
  if (task == 0) {
    // Давление помнит прошлый шаг и понемногу сходится к состоянию: место измерено по частицам и дрожит.
    let state = (pressureOf(held_(i), volume) - world.outside * ATMOSPHERE) / unitOf();
    // Состоянию верим только у больших объёмов: у маленького кармана место меряется грубо, и поправка толкала бы воду.
    // Место прыгает целыми клетками, поэтому за шаг верим состоянию не больше чем вдвое.
    // Газа стало больше – давление выросло сразу во столько же раз. Ждать нельзя: вода кипела бы, не замечая своего же пара.
    let had = sum(i, AMOUNT); let was = select(pressureOf(held_(i), volume), absolute(press[i]) * sum(i, GROWN) / max(had, 0.001), had > 0.05 && !vented(i)); let base = world.outside * ATMOSPHERE;
    let sane = clamp(state, (0.5 * was - base) / unitOf(), (2 * was + 100 - base) / unitOf());
    let q = mix((was - base) / unitOf(), sane, select(0.02 * trusted(volume), 1f, vented(i))); 
    // Пустота и воздух, который уходит в щель, сколько места ни дай, ничего не просят: воду держит только сжатый газ.
    let free = vented(i) || absolute(q) < 1; let need = select(volumeOf(held_(i), absolute(q)), volume, free);
    keep(i, LAST, q); keep(i, PRESS, q);
    keep(i, WANT, clamp(volume - need, -0.3 * volume, 0.3 * volume) * 0.25 * world.size / world.dt);
  } else { keep(i, PRESS, 0); }
  atomicStore(&pile[i * 24u + INFLUX], 0); atomicStore(&pile[i * 24u + GIVE], 0);
}
