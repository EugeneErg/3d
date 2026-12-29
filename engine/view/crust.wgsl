// Из накопленного – где поверхность. Заодно накопитель обнуляется. Пустые клетки пропускаем.
@group(0) @binding(3) var crust: texture_storage_3d<rgba16float, write>; // есть ли здесь твёрдое (больше нуля), тонкая жидкость – расстояние внутрь, номер вещества твёрдого, его температура
@group(0) @binding(4) var plane: texture_storage_3d<rgba16float, write>; // грань твёрдого у этого узла: куда смотрит и насколько узел внутри неё; длина 1 – острая, половина – сглаженная, 0 – граней нет
@group(0) @binding(5) var<storage, read> place: array<vec4f>;
@group(0) @binding(6) var<storage, read> shape: array<vec4f>;
@group(0) @binding(7) var owner: texture_storage_3d<r32uint, write>; // чья это грань: номер частицы плюс один
const SURE = 1.5; // где у узла есть грань, решает она, а частицы лишь говорят, что твёрдое рядом
const OFFSET = 8f; // ноль в накопителе занят: он значит, что здесь ничего нет
fn got(i: u32) -> f32 { return f32(atomicExchange(&heap[i], 0)) / ONE; }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= many()) || atomicLoad(&near[yard(c / field.fine)]) == 0) { return; }
  let i = spot(c); var out = vec4f(-1, -1, 0, 0); var flat = vec4f(0); var whose_ = 0u; let wet = got(i + WET); if (wet > 0) { out.y = max(wet - OFFSET, -1f); }
  if (freezes) {
    let f = i + FIRM; let w = got(f); let x = vec3f(got(f + 1u), got(f + 2u), got(f + 3u)); let warm = got(f + 4u); let face = atomicExchange(&heap[f + 5u], 0); let many_ = got(f + 6u); let soft = got(f + 7u);
    let keeper = atomicExchange(&heap[f + OWNS], 0); let turns = vec3f(got(f + TURNS), got(f + TURNS + 1u), got(f + TURNS + 2u));
    if (w > 0.002) {
      // Без граней поверхность там, где до среднего места частиц полшага (Zhu и Bridson, 2005). С гранями частицы лишь говорят, есть ли здесь твёрдое вообще.
      var in_ = 0.5 - length(x) / w;
      if (face > 0) {
        let p = u32(face % PARTY); whose_ = p + 1u; let n = normalize(shape[p * FACET].xyz); let k = f32(field.fine) / field.size;
        flat = vec4f(n, shape[p * FACET].w * k - dot(vec3f(c) + 0.5 - place[p].xyz * k, n)); in_ += SURE;
      } else if (many_ > 0.001 && dot(turns, turns) > 1e-6) { flat = vec4f(normalize(turns) * 0.5, -soft / many_); in_ += SURE; }
      out = vec4f(in_, out.y, f32((keeper / i32(BODIES)) % 8), warm / w);
    }
  }
  textureStore(crust, c, out); textureStore(plane, c, flat); if (freezes) { textureStore(owner, c, vec4u(whose_)); }
}
