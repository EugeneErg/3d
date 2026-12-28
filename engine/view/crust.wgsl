// Из накопленного – расстояние до поверхности, в шагах: внутри больше нуля. Заодно накопитель обнуляется.
@group(0) @binding(2) var crust: texture_storage_3d<rgba16float, write>; // твёрдое, тонкая жидкость, зерно, доля чужого вещества
fn got(i: u32) -> f32 { return f32(atomicExchange(&heap[i], 0)) / ONE; }
// Сумма весов там, где на узел приходится по частице. Одинокая капля меньше шага узлов терялась бы между ними, поэтому она рисуется чуть крупнее.
const CROWD = 2.15;
// Поверхность – там, где до среднего места соседних частиц остаётся size.
fn deep(i: u32, size: f32, w: f32) -> f32 { let x = vec3f(got(i + 1u), got(i + 2u), got(i + 3u)); return select(-1f, size - length(x) / max(w, 0.0001), w > 0.002); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= many())) { return; }
  let i = spot(c); var out = vec4f(-1, -1, 0, 0);
  if (atomicLoad(&heap[i + WET]) != 0) { let w = got(i + WET); let size = mix(0.75, 0.5, min(w / CROWD, 1f)) * got(i + WET + 4u) / max(w, 0.0001); out.y = deep(i + WET, size, w); }
  if (freezes) { let f = i + FIRM; if (atomicLoad(&heap[f]) != 0) { let w = got(f); out = vec4f(deep(f, 0.5, w), out.y, got(f + 4u) / max(w, 0.0001), got(f + 5u) / max(w, 0.0001)); } }
  textureStore(crust, c, out);
}
