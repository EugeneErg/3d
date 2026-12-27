// Частицы говорят клетке, сколько в ней чего и сколько тепла. Вылившаяся за край мира уходит наружу.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count) { return; }
  var m = mixes[p];
  if (massOf(&m) <= 0) { return; }
  let gone = place[p].y < -500; let i = select(node(cellOf(place[p].xyz)), outsideNode(), gone);
  for (var k = 0u; k < world.kinds; k++) { atomicAdd(&book[i * PAGE + HELD + k], fair(m.kg[k] / kgUnit() / f32(COARSE), p + k)); }
  atomicAdd(&book[i * PAGE + HELD + HEAT], fair(m.heat / world.joule / f32(COARSE), p));
  if (gone) { atomicOr(&book[i * PAGE + TOUCHED], 1); mixes[p] = Mix(); }
}
