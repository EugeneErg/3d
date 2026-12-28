// Из накопленного – расстояние до поверхности, в шагах: внутри больше нуля. Заодно накопитель обнуляется.
@group(0) @binding(2) var crust: texture_storage_3d<rgba16float, write>; // твёрдое, тонкая жидкость, зерно, доля чужого вещества
fn got(i: u32) -> f32 { return f32(atomicExchange(&heap[i], 0)) / ONE; }
fn deep(i: u32) -> vec2f { let w = got(i); let x = vec3f(got(i + 1u), got(i + 2u), got(i + 3u)); return select(vec2f(-1, 0), vec2f(0.5 - length(x) / max(w, 0.0001), w), w > 0.002); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= many())) { return; }
  let i = spot(c); let firm = deep(i); let thin = deep(i + 6u); let g = got(i + 4u); let o = got(i + 5u); let w = max(firm.y, 0.0001);
  textureStore(crust, c, vec4f(firm.x, thin.x, g / w, o / w));
}
