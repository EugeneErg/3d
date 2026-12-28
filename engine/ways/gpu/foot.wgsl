// Узел, которому частица куска отдаёт свою долю k. Доля, что пришлась на стенку, остаётся рядом с ней.
fn foot(x: vec3f, s: Spot, k: u32, a: u32) -> vec3u { var q = s.base + corner(k); if (room[node(q)].x == 1) { let n = q[a]; q = cellOf(x); q[a] = n; } return q; }
