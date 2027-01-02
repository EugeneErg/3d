// Узел, которому частица куска отдаёт свою долю k. Доля, что пришлась на стенку, остаётся рядом с ней.
fn foot(x: vec3f, s: Spot, k: u32, a: u32) -> vec3u { var q = s.base + corner(k); if (room[node(q)].x == 1) { let n = q[a]; q = cellOf(x); q[a] = n; } return q; }
// Точка твёрдого – кубик в 1/SIDES клетки, и грань получает ту его часть, что лежит в её клетке. Размазывали её на целую клетку, как частицу воды, – углы выходили полупустыми, вода их обтекала, и лёгкое всплывало слишком резво.
const SIDES = 2f;
fn stance(x: vec3f, a: u32) -> Spot { var s = spot(x, a); s.part = clamp((s.part - 0.5) * SIDES + 0.5, vec3f(0), vec3f(1)); return s; }
// Точка твёрдого в месте x отмечает на гранях, сколько места там заняла, bulk частиц: тем же весом, каким потом давление грани толкнёт её. Поэтому край куска ходит плавно, а не клетками.
fn tread(x: vec3f, bulk: f32, who: i32) {
  for (var a = 0u; a < 3u; a++) { let s = stance(x, a); for (var k = 0u; k < 8u; k++) { let i = node(foot(x, s, k, a)); atomicAdd(&clump[slot(i, TAKES + a)], i32(share(corner(k), s.part) * bulk * STAMP)); atomicMax(&clump[slot(i, OWNER)], who); } }
}
// Куску r достался толчок push в far от его середины. Складывают целыми, читает total.
fn pushed(r: u32, by: vec3f, far: vec3f) {
  let push = by * FINELY; let turn = cross(far, push);
  for (var b = 0u; b < 3u; b++) { atomicAdd(&clump[body(r, LEAN + b)], i32(round(push[b]))); atomicAdd(&clump[body(r, LEAN + 3u + b)], i32(round(turn[b]))); }
}
