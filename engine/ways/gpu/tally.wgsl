@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  let who = owner(c, i);
  room[i].y = sum(i, INFLUX); gas[i] = vec4f(sum(i, OWN), sum(i, VAPOUR), gas[i].zw);
  if (who <= 0) { return; }
  let r = u32(who - 1); let v = space(i);
  // Щель – свойство сосуда: у его крышки, то есть у стенки над этой клеткой.
  if (me == AIR && room[i + stride().y].x == 1 && c.y > 1u && world.gap > 0) { atomicAdd(&pile[r * 24u + GIVE], 1); }
  add(r, VOLUME, v); addFair(r, AMOUNT, room[i].y); addFair(r, SUMOWN, gas[i].x); addFair(r, SUMVAPOUR, gas[i].y); add(r, LAST, press[i] * v / 16);
}
