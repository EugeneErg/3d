// Слой тоньше полутора клеток на стенке. Сглаженная по всем сторонам наполненность его не видит: воздуха над ним больше, чем его самого. Поэтому меряем толщину поперёк стенки.
// Поверхность слоя – там, где ей и место: выше середины клетки её скажет сама наполненность. Ниже середины точки давления над водой нет, и его даёт edges: вес слоя.
@group(0) @binding(2) var<storage, read_write> seen: array<vec4f>;
@group(0) @binding(4) var<storage, read_write> flow: array<vec4f>;
@group(0) @binding(5) var<storage, read_write> before: array<vec4f>;
@group(0) @binding(8) var<storage, read_write> room: array<vec4f>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= world.cells)) { return; } let i = node(c); let own = max(room[i].w, 0f);
  if (before[i].w == SOLID || before[i].w == OUTSIDE || own == 0 || flow[i].w > own) { return; } // нет воды – нет и слоя; где тело, слой мерить нечем
  let e = sole(c); if (all(e == vec3i(0))) { return; }
  let up = vec3i(c) - e; var above = 0f; if (all(up >= vec3i(0)) && all(up < vec3i(world.cells))) { let j = node(vec3u(up)); if (before[j].w == LIQUID || before[j].w == SOLID) { return; } above = seen[j].w; }
  let t = clamp(layered(c, e) - 0.5, 0f, 0.98); before[i].w = LIQUID; seen[i].w = (0.5 - t * min(above, 0.5)) / (1 - t);
}
