// Каждый связный объём газа узнаёт, сколько в нём места, чего и сколько тепла.
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; }
  let i = node(c); let me = before[i].w;
  if (me == SOLID) { return; }
  let who = owner(c, i);
  if (who <= 0) { return; }
  let r = u32(who - 1); let v = space(i);
  // Щель – свойство сосуда: у его крышки, то есть у стенки над этой клеткой.
  if (me == AIR && room[i + stride().y].x == 1 && world.gap > 0) { atomicAdd(&pile[r * 24u + GIVE], 1); }
  add(r, VOLUME, v); add(r, LAST, press[i] * v / 16);
  for (var k = 0u; k < world.kinds; k++) { atomicAdd(&pile[r * 24u + SUMS + k], fair(cells[i].body.kg[k] / kgUnit() / f32(COARSE), i + k)); }
  atomicAdd(&pile[r * 24u + SUMS + HEAT], fair(cells[i].body.heat / world.joule / f32(COARSE), i));
}
