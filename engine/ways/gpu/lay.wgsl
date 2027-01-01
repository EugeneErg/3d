// Тонкий слой для картинки: к какой стенке лежит и где его поверхность. Сглаженная наполненность его не показывает, а рисовать по частицам – рябь: их на клетку одна-две.
// Поверхность берём ту же, по которой слой растекается (slab): среднюю толщину вокруг. Но среднюю по мокрому: одна капля – это капля в толщину частицы, а не размазанная по девяти клеткам.
@group(0) @binding(7) var<storage, read_write> sheet: array<vec2f>; // x – стенка: 1–3 – с малой стороны по x, y, z, 4–6 – с большой, ноль – слоя нет; y – высота поверхности над ней, клеток, у сухого места чуть ниже стенки
// Мокро ли место, от нуля до единицы. Частица ровно между четырьмя клетками даёт каждой четверть себя – это уже мокро. Растёт плавно: скачок мигал бы на экране от сдвига в сотую миллиметра.
fn damp(deep: f32) -> f32 { return min(4 * deep * world.rest, 1f); }
fn laid(c: vec3u) -> vec2f {
  let i = node(c); if (before[i].w == SOLID || before[i].w == OUTSIDE || bodily(i)) { return vec2f(0); } let s = sole(c); if (all(s == vec3i(0))) { return vec2f(0); }
  let up = vec3i(c) - s; if (open_(up) && before[node(vec3u(up))].w == LIQUID) { return vec2f(0); } let deep = slab[i].x; if (deep == 0 || deep > 0.5) { return vec2f(0); }
  let own = slab[i].w; var wet = 0f; var most = 0f; for (var k = 0; k < 9; k++) { let d = slab[node(vec3u(aside(c, s, k)))].w; wet += f32(weigh_(k)) * damp(d); most = max(most, d); }
  if (own == 0 && most > 0.5) { return vec2f(0); } // сухо у подножия большой воды: её край знает наполненность
  let code = f32(dot(abs(s), vec3i(1, 2, 3)) + select(0, 3, s.x + s.y + s.z > 0)); return vec2f(code, min(mix(-0.25 / world.rest, deep * 16 / max(wet, 1f), damp(own)), 0.5));
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) { if (all(c < world.cells)) { sheet[node(c)] = laid(c); } }
