// Тело занимает место на сетке, как занимали бы его частицы. Движения сетке не отдаёт: своё оно помнит само.
@group(0) @binding(6) var<storage, read_write> pile: array<atomic<i32>>;
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= points.many) { return; } let m = markOf(p); if (!m.inside || m.bulk <= 0) { return; }
  let own = node(cellOf(m.x)); let s = spot(m.x, 3u);
  for (var k = 0u; k < 8u; k++) { let i = node(s.base + corner(k)); atomicAdd(&pile[select(i, own, room[i].x != 0) * PILE + FIRMS], i32(round(m.bulk * share(corner(k), s.part) * STAMP))); }
  atomicAdd(&pile[own * PILE + MARKS], 1);
}
