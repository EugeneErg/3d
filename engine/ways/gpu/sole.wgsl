// Тонкий слой: вода лежит на стенке, к которой её тянет. Полки flow и before – у того, кто спрашивает.
// Какая соседняя стенка держит клетку: её направление, или ноль, если под клеткой не стенка. «Низа» у мира нет, есть тяга в этом месте.
fn sole(c: vec3u) -> vec3i {
  let g = pull((vec3f(c) + 0.5) * world.size); var to = vec3i(0); var most = 0f;
  for (var a = 0u; a < 3u; a++) { var e = vec3i(0); e[a] = select(-1, 1, g[a] > 0); let q = vec3i(c) + e; if (abs(g[a]) > most && all(q >= vec3i(0)) && all(q < vec3i(world.cells)) && before[node(vec3u(q))].w == SOLID) { most = abs(g[a]); to = e; } }
  return to;
}
// Толщина слоя над стенкой e, клеток: сколько воды в клетке и над ней, в среднем с соседями вдоль стенки – в одной клетке слишком мало частиц.
fn layered(c: vec3u, e: vec3i) -> f32 {
  var sum = 0f; var n = 0f; let a = select(select(2, 1, e.y != 0), 0, e.x != 0); let b = (a + 1) % 3; let d = (a + 2) % 3;
  for (var k = 0; k < 9; k++) {
    var o = vec3i(0); o[b] = k % 3 - 1; o[d] = k / 3 - 1; let q = vec3i(c) + o; if (any(q < vec3i(0)) || any(q >= vec3i(world.cells))) { continue; } let i = node(vec3u(q)); if (before[i].w == SOLID) { continue; }
    let w = f32((2 - abs(o[b])) * (2 - abs(o[d]))); let up = q - e; n += w; sum += w * flow[i].w; if (all(up >= vec3i(0)) && all(up < vec3i(world.cells))) { let j = node(vec3u(up)); if (before[j].w != SOLID) { sum += w * flow[j].w; } }
  }
  return sum / max(n, 1f);
}
