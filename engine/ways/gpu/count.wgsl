// Частицы говорят клетке, сколько в ней чего и сколько тепла. Вылившаяся за край мира уходит наружу.
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count) { return; }
  var m = mixes[p];
  if (massOf(&m) <= 0) { return; }
  if (place[p].y < -500) {
    for (var k = 0u; k < world.kinds; k++) { outward(k, fair(m.kg[k] / kgUnit() / f32(COARSE), p + k)); }
    outward(HEAT, fair(m.heat / world.joule / f32(COARSE), p)); mixes[p] = Mix(); return;
  }
  let t = denseWarmth(&m); let i = page(node(cellOf(place[p].xyz)), firm(&m, t) > PACKED);
  for (var k = 0u; k < world.kinds; k++) { atomicAdd(&book[i * PAGE + HELD + k], fair(m.kg[k] / kgUnit() / f32(COARSE), p + k)); }
  atomicAdd(&book[i * PAGE + HELD + HEAT], fair(m.heat / world.joule / f32(COARSE), p));
  if (world.warm == 0) { return; }
  // Почти испарившаяся частица и тепла берёт почти ничего: всё делится по объёму.
  atomicAdd(&book[i * PAGE + OWN + chief(&m)], fair(m.heat / world.joule / f32(COARSE), p));
  let part = shareOf(&m, t); let at = fract(place[p].xyz / world.size);
  for (var k = 0u; k < 6u; k++) { if (near(at, k)) { atomicAdd(&book[i * PAGE + NEAR + k], fair(part * PARTS, p)); } }
  let own = soaks(&m, t); atomicAdd(&book[i * PAGE + SOAK], i32(own * SOAKS)); atomicAdd(&book[i * PAGE + WARM], fair(own * t * WARMS, p)); atomicAdd(&book[i * PAGE + HOLDS], fair(part * RESISTS / conductsAt(&m, t), p)); atomicAdd(&book[i * PAGE + MANY], fair(part * PARTS, p));
}
