// Слой, второе и третье: толщина вокруг столбика, потом – что даёт энергии ещё капля в нём. Оба раза одни и те же веса соседей: тогда это уклон одной энергии.
override last = 0;
fn heaped(c: vec3i, k: u32) -> f32 { return f32(atomicLoad(&pile[node(vec3u(c)) * PILE + k])) / GRAIN; }
// Выше полуклетки уровень держит уже давление сетки.
// За кромкой, где стенки внизу нет, толщины у слоя нет – там или обрыв, или большая вода. Что именно, говорит сама клетка: сочти её сухой всегда, и вода стекала бы в «обрыв» с каждой ступеньки на дне пруда, сама собой и без конца.
fn cost(c: vec3i) -> f32 { let i = node(vec3u(c)); if (bodily(i)) { return 0f; } let deep = select(slab[i].x, flow[i].w, all(sole(vec3u(c)) == vec3i(0))); return min(deep - 0.5, 0f) + slab[i].y * exp(-deep * world.rest); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; } let i = node(c); if (before[i].w == SOLID) { return; } let s = sole(c); if (all(s == vec3i(0))) { return; }
  var sum = vec2f(0);
  for (var k = 0; k < 9; k++) { let q = aside(c, s, k); let w = f32(weigh_(k)); if (last == 1) { sum.x += w * cost(q); } else { sum += w * vec2f(heaped(q, LIQUIDS), heaped(q, ROOMS)); } }
  if (last == 1) { slab[i].z = sum.x / 16; return; } slab[i] = vec4f(sum.x / 16 / world.rest, sum.y / max(sum.x, 1e-6), 0, heaped(vec3i(c), LIQUIDS) / world.rest);
}
