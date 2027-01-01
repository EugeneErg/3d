// Из накопленного – где поверхность тонкой жидкости: насколько узел внутри неё. Заодно накопитель обнуляется. Пустые клетки пропускаем.
@group(0) @binding(3) var crust: texture_storage_3d<rgba16float, write>;
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= many()) || atomicLoad(&near[yard(c / field.fine)]) == 0) { return; }
  let wet = f32(atomicExchange(&heap[spot(c)], 0)) / ONE; textureStore(crust, c, vec4f(select(-1f, max(wet - OFFSET, -1f), wet > 0), 0, 0, 0));
}
