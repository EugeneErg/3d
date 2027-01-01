// К какой стенке тянет в этой точке: её направление, или ноль, если под клеткой c не стенка. То же, что sole, но по разметке клеток: её знают и программы частиц.
fn floorOf(x: vec3f, c: vec3u) -> vec3i {
  let g = pull(x); var most = 0f; var to = vec3i(0);
  for (var a = 0u; a < 3u; a++) { var e = vec3i(0); e[a] = select(-1, 1, g[a] > 0); if (abs(g[a]) > most && firm_(vec3i(c) + e)) { most = abs(g[a]); to = e; } }
  return to;
}
fn firm_(q: vec3i) -> bool { return any(q < vec3i(0)) || any(q >= vec3i(world.cells)) || room[node(vec3u(q))].x == 1; }
// Как высоко точка над стенкой e, клеток.
fn aloft(x: vec3f, c: vec3u, e: vec3i) -> f32 { let f = x / world.size - vec3f(c) - 0.5; return 0.5 - dot(f, vec3f(e)); }
// Под поверхностью ли точка, тонкий слой тоже в счёт. Тоньше полклетки (film) его поверхность ниже середины, а вокруг может быть сухо: под ней вся вода до толщины слоя,
// сколько бы сухого ни было рядом; выше – брызга, ей ещё падать. Полка flow – у того, кто спрашивает.
fn under(x: vec3f) -> f32 {
  let c = cellOf(x); let i = node(c); if (seen[i].w != 0.5) { return inside(x); }
  return select(0f, 1f, aloft(x, c, floorOf(x, c)) <= max(flow[i].w, 1 / world.rest));
}
