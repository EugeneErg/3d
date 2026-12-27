// Газ в объёме распределён ровно. Корень готовит уравнение своего давления.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  let who = owner(c, i); let v = clamp(1 - flow[i].w, 0f, 1f);
  if (who == 0) { room[i].y = v * world.outside; if (me == AIR) { press[i] = 0; } }
  if (who > 0) {
    let r = u32(who - 1);
    room[i].y = sum(r, AMOUNT) * v / max(sum(r, VOLUME), 0.001);
    if (me == AIR) { press[i] = sum(r, LAST) * 16 / max(sum(r, VOLUME), 0.001); }
  }
  room[i].z = 0;
  if (who == NONE && me == LIQUID) { room[i].z = volumeOf(room[i].y, absolute(press[i])); }
}
