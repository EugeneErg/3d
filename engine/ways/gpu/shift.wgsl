@group(0) @binding(2) var<storage, read_write> motion: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(6) var<storage, read_write> mixes: array<Mix>;
const HOP = 0.25; // дальше этой доли клетки за шаг частицу не сдвигаем
@compute @workgroup_size(64) fn main(@builtin(global_invocation_id) id: vec3u) {
  let p = id.x;
  if (p >= world.count || left_(place[p])) { return; }
  if (mixes[p].apart > 0 || mixes[p].jet > 0) { return; }
  dodges = true; let x = place[p].xyz; var way = vec3f(0);
  for (var c = 0u; c < 3u; c++) {
    let s = spot(x, c);
    for (var k = 0u; k < 8u; k++) { let o = corner(k); way[c] += share(o, s.part) * flow[node(s.base + o)][c]; }
  }
  way *= world.dt * under(x); way *= min(1f, HOP * world.size / max(length(way), 0.000001));
  let to = settleAt(travel(x, way).at); place[p] = vec4f(to, place[p].w);
  if (left_(vec4f(to, 0))) { return; }
  // На новом месте вода течёт чуть иначе. Со старой скоростью сдвинутые частицы раскачивали бы волну (Lind и др., 2012).
  for (var c = 0u; c < 3u; c++) { motion[p * 3u + c].x += dot(motion[p * 3u + c].yzw, to - x); }
}
