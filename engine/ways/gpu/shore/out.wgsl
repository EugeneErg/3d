// Воде внутри тела места нет: частица, которая там оказалась, выходит через ближайшую грань. Скорость её не меняется, как и при любой правке места (shift): толчок ей и телу даёт давление.
@group(0) @binding(4) var<storage, read_write> place: array<vec4f>;
const SLIP = 0.25; // дальше этой доли клетки за шаг частицу не сдвигаем
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x; if (p >= world.count || left_(place[p])) { return; } let x = place[p].xyz; let who = atomicLoad(&clump[slot(node(cellOf(x)), KEY)]); if (who == 0) { return; }
  let b = bodies[who - 1]; if (!swims(b)) { return; } let q = back(b.turn, x - b.at); var deep = 1e9; var way = vec3f(0);
  if (b.planes.y == 0) { let r = length(q); deep = b.round - r; way = q / max(r, 1e-9); }
  for (var k = 0u; k < b.planes.y; k++) { let s = shape[b.planes.x + k]; let d = s.w + b.round - dot(s.xyz, q); if (d < deep) { deep = d; way = s.xyz; } }
  if (deep <= 0) { return; } let to = x + turned(b.turn, way) * min(deep, SLIP * world.size);
  if (all(to > vec3f(0)) && all(to < vec3f(world.cells) * world.size) && room[node(cellOf(to))].x == 0) { place[p] = vec4f(to, place[p].w); }
}
