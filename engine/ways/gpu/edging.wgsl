// Лежит ли клетка на стенке s, вдоль которой идёт направление a.
fn beside(c: vec3u, s: vec3i, a: u32) -> bool { return any(s != vec3i(0)) && s[a] == 0 && all(sole(c) == s); }
// Край лужи возле клетки, Н/м: x – как тянет к себе, y – сколько держится за стенку; z – плотность, кг/м³.
fn edging(c: vec3u) -> vec3f {
  var m = whose(c); let all = massOf(&m); if (all <= 0) { return vec3f(0, 0, world.density); } var r = vec3f(0, 0, blend(&m, denseWarmth(&m)).density);
  for (var k = 0u; k < world.kinds; k++) { let x = max(m.kg[k], 0f) / all; r.x += x * world.kind[k].draws; r.y += x * world.kind[k].clings; } return r;
}
