// Что стоит в клетке c, за краем мира – стенка; и шаг в соседнюю вдоль оси a. Полка before – у того, кто спрашивает.
fn kind(c: vec3i) -> f32 { if (any(c < vec3i(0)) || any(c >= vec3i(world.cells))) { return SOLID; } return before[node(vec3u(c))].w; }
fn along(a: u32) -> vec3i { var e = vec3i(0); e[a] = 1; return e; }
