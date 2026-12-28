// Из накопленного – расстояние до поверхности, в шагах: внутри больше нуля. Заодно накопитель обнуляется. Пустые клетки пропускаем.
@group(0) @binding(3) var crust: texture_storage_3d<rgba16float, write>; // твёрдое, тонкая жидкость, номер вещества твёрдого, его температура
const OFFSET = 8f; // ноль в накопителе занят: он значит, что здесь ничего нет
fn got(i: u32) -> f32 { return f32(atomicExchange(&heap[i], 0)) / ONE; }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= many()) || atomicLoad(&near[yard(c / field.fine)]) == 0) { return; }
  let i = spot(c); var out = vec4f(-1, -1, 0, 0); let wet = got(i + WET); if (wet > 0) { out.y = max(wet - OFFSET, -1f); }
  if (freezes) {
    let f = i + FIRM; let w = got(f); let x = vec3f(got(f + 1u), got(f + 2u), got(f + 3u)); let keeper = atomicExchange(&heap[f + OWNS], 0); let warm = got(f + 4u); let face = got(f + 5u); let many_ = got(f + 6u); let soft = got(f + 7u);
    if (w > 0.002) {
      // Поверхность – по граням; частицы лишь говорят, есть ли здесь твёрдое вообще. Без граней – там, где до среднего места частиц полшага (Zhu и Bridson, 2005).
      var in_ = 0.5 - length(x) / w; if (face > 0 || many_ > 0.001) { in_ += 0.5; } if (face > 0) { in_ = min(in_, OFFSET - face); } if (many_ > 0.001) { in_ = min(in_, -soft / many_); }
      out = vec4f(in_, out.y, f32((keeper / i32(BODIES)) % 8), warm / w);
    }
  }
  textureStore(crust, c, out);
}
