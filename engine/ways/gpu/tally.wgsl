// Связный объём газа узнаёт, сколько в нём места и сколько газа. Давление в нём одно: звук проходит его быстрее шага.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == SOLID) { return; }
  let who = owner(c, i); var m = cells[i].body; var fog = cells[i].grain;
  let t = gasWarmth(&m, &fog); let amount = amountOf(&m, t);
  if (me != LIQUID) { seen[i].x = t; seen[i].z = 0; }
  seen[i].y = amount;
  if (me == LIQUID) {
    // Удар длится меньше, чем растёт пузырь, поэтому пару и пузырям важно давление, среднее за двадцатую секунды.
    let p = absolute(press[i]); room[i].y = select(mix(room[i].y, p, min(world.dt / 0.05, 1f)), p, room[i].y == 0);
  } else { room[i].y = 0; }
  room[i].z = select(0f, volumeOf(amount, room[i].y), who == NONE && me == LIQUID);
  if (me == AIR && who == 0) { press[i] = 0; }
  if (who <= 0) { return; }
  let r = u32(who - 1); let v = space(i);
  if (me == AIR && leaky(c)) { atomicAdd(&pile[r * 24u + GIVE], 1); atomicAdd(&pile[r * 24u + 20u], 1); }
  add(r, VOLUME, v); add(r, LAST, press[i] * v / 16); add(r, AMOUNT, amount);
}
