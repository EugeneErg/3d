// Тонкий слой: вода лежит на стенке, к которой её тянет. Полки flow и before – у того, кто спрашивает.
// Какая соседняя стенка держит клетку: её направление, или ноль, если под клеткой не стенка. «Низа» у мира нет, есть тяга в этом месте.
fn sole(c: vec3u) -> vec3i {
  let g = pull((vec3f(c) + 0.5) * world.size); var to = vec3i(0); var most = 0f;
  for (var a = 0u; a < 3u; a++) { var e = vec3i(0); e[a] = select(-1, 1, g[a] > 0); let q = vec3i(c) + e; if (abs(g[a]) > most && all(q >= vec3i(0)) && all(q < vec3i(world.cells)) && before[node(vec3u(q))].w == SOLID) { most = abs(g[a]); to = e; } }
  return to;
}
// Толщина слоя над стенкой e, клеток: сколько воды в клетке и над ней, в среднем с соседями вдоль стенки – в одной клетке слишком мало частиц.
// За боковой стенкой – зеркало: тогда каждый столбик влияет на соседа ровно так, как сосед на него. Иначе действие не равно противодействию, и слой у стенки разгоняет сам себя.
fn column(c: vec3i, e: vec3i) -> f32 { let up = c - e; var w = flow[node(vec3u(c))].w; if (all(up >= vec3i(0)) && all(up < vec3i(world.cells))) { let j = node(vec3u(up)); if (before[j].w != SOLID) { w += flow[j].w; } } return w; }
fn open_(q: vec3i) -> bool { return all(q >= vec3i(0)) && all(q < vec3i(world.cells)) && before[node(vec3u(q))].w != SOLID; }
// Столбик k из девяти вокруг c и его вес: 1, 2, 4.
fn aside(c: vec3u, e: vec3i, k: i32) -> vec3i {
  let a = select(select(2, 1, e.y != 0), 0, e.x != 0); let b = (a + 1) % 3; let d = (a + 2) % 3; let o = vec2i(k % 3, k / 3) - 1; var q = vec3i(c);
  q[b] += o.x; if (!open_(q)) { q[b] = i32(c[b]); } let r = q[d]; q[d] += o.y; if (!open_(q)) { q[d] = r; } if (!open_(q)) { q = vec3i(c); } return q;
}
fn weigh_(k: i32) -> i32 { return (2 - abs(k % 3 - 1)) * (2 - abs(k / 3 - 1)); }
fn layered(c: vec3u, e: vec3i) -> f32 { var sum = 0f; for (var k = 0; k < 9; k++) { sum += f32(weigh_(k)) * column(aside(c, e, k), e); } return sum / 16; }
