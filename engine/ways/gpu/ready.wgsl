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
    // Прибыло газа – давление выросло на столько, сколько эта прибавка даёт в таком объёме. Ждать нельзя: вода кипела бы, не замечая своего же пара.
    // Умножать прошлое давление на рост количества нельзя: в только что открывшемся кармане газа почти нет, и глоток пара дал бы десятки атмосфер.
    let base = world.outside * ATMOSPHERE; let was = select(max(absolute(press[i]) + (sum(i, GROWN) - sum(i, AMOUNT)) / volume * ATMOSPHERE, 0f), pressureOf(held_(i), volume), vented(i));
    let sane = clamp(state, (0.5 * was - base) / unitOf(), (2 * was + 100 - base) / unitOf());
    let q = mix((was - base) / unitOf(), sane, select(0.02 * trusted(volume), 1f, vented(i))); 
    // Пустота и воздух, который уходит в щель, сколько места ни дай, ничего не просят: воду держит только сжатый газ.
    let free = vented(i) || absolute(q) < 1; let need = select(volumeOf(held_(i), absolute(q)), volume, free);
    keep(i, LAST, q); keep(i, PRESS, q);
    keep(i, WANT, clamp(volume - need, -0.3 * volume, 0.3 * volume) * GENTLY * world.size / world.dt);
  } else { keep(i, PRESS, 0); }
  atomicStore(&pile[i * PILE + INFLUX], 0); atomicStore(&pile[i * PILE + GIVE], 0);
}
