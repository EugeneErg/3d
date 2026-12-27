@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  let who = owner(c, i);
  room[i].y = sum(i, INFLUX);
  if (who <= 0) { return; }
  let r = u32(who - 1); let v = clamp(1 - flow[i].w, 0f, 1f);
  add(r, VOLUME, v); add(r, AMOUNT, room[i].y); add(r, LAST, press[i] * v / 16);
}
