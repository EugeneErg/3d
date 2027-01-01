// Карта слоя: к какой стенке лежит и где его поверхность. По ней слой рисуют (view/skin) и раздвигают в нём частицы (space). Сглаженная наполненность тонкий слой не показывает, а рисовать по частицам – рябь: их на клетку одна-две.
// Поверхность берём ту же, по которой слой растекается (slab): среднюю толщину вокруг. Но среднюю по мокрому: одна капля – это капля в толщину частицы, а не размазанная по девяти клеткам.
// До полутора клеток толщины способ один. Раньше их было два, до полуклетки и выше, и на стыке шла складка. Толще – это уже большая вода.
@group(0) @binding(7) var<storage, read_write> sheet: array<vec2f>; // x – стенка: 1–3 – с малой стороны по x, y, z, 4–6 – с большой, ещё плюс 6 – она через клетку, ноль – слоя нет; y – высота поверхности над гранью этой клетки, клеток: бывает и ниже неё
// Мокро ли место, от нуля до единицы. Частица ровно между четырьмя клетками даёт каждой четверть себя – это уже мокро. Растёт плавно: скачок мигал бы на экране от сдвига в сотую миллиметра.
fn damp(deep: f32) -> f32 { return min(4 * deep * world.rest, 1f); }
const THICK = 1.5;
fn laid(c: vec3u) -> vec2f {
  let i = node(c); if (before[i].w == SOLID || before[i].w == OUTSIDE || bodily(i)) { return vec2f(0); }
  let f = footing((vec3f(c) + 0.5) * world.size); if (all(f.s == vec3i(0))) { return vec2f(0); } let foot = node(f.at); let up = f32(any(f.at != c));
  let deep = slab[foot].x; if (deep == 0 || deep > THICK || bodily(foot)) { return vec2f(0); }
  var wet = 0f; for (var k = 0; k < 9; k++) { wet += f32(weigh_(k)) * damp(slab[node(vec3u(aside(f.at, f.s, k)))].w); }
  let code = f32(dot(abs(f.s), vec3i(1, 2, 3)) + select(0, 3, f.s.x + f.s.y + f.s.z > 0)); return vec2f(code + 6 * up, min(mix(-0.25 / world.rest, deep * 16 / max(wet, 1f), damp(slab[foot].w)), THICK) - up);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) { if (all(c < world.cells)) { sheet[node(c)] = laid(c); } }
