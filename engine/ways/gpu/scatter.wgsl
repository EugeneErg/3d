// Частицы отдают сетке массу и движение. Складываем целыми числами: сумма не зависит от порядка.
@group(0) @binding(1) var<storage, read_write> place: array<vec4f>;
@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> pile: array<atomic<i32>>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
const ONE = 65536f;
fn put(i: u32, v: f32) { atomicAdd(&pile[i], i32(round(v * ONE))); }

@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count || place[p].y < -500) { return; }
  var m = mixes[p]; if (massOf(&m) <= 0) { return; }
  let x = place[p].xyz; let one = world.whole / world.rest;
  // Движение взвешиваем массой, наполненность – объёмом: у смеси они не пропорциональны.
  let mass = massOf(&m) / one; let bulk = bulkOf(&m, denseWarmth(&m)) * world.density / one; let flows = m.apart == 0;
  // Кусок свою скорость сетке не отдаёт: иначе он тащил бы за собой слой жидкости толщиной в клетку.
  for (var c = 0u; c < 3u && flows; c++) {
    let row = motion[p * 3u + c];
    let s = spot(x, c);
    for (var k = 0u; k < 8u; k++) {
      let o = corner(k); let w = mass * share(o, s.part); let i = node(s.base + o) * PILE;
      put(i + SHED + c, w * (row.x + world.size * dot(row.yzw, vec3f(o) - s.part)));
      put(i + LOAD + c, w);
    }
  }
  let own = node(cellOf(x));
  let s = spot(x, 3u);
  for (var k = 0u; k < 8u; k++) {
    let o = corner(k); let i = node(s.base + o);
    let j = select(i, own, room[i].x != 0) * PILE; let w = share(o, s.part);
    put(j + FULL, bulk * w); if (flows) { put(j + LIQUIDS, mass * w); put(j + ROOMS, bulk * w); }
  }
  if (bulk > 0.1) { atomicAdd(&pile[own * PILE + MARKS], 1); }
}
