// Пустые места крупно, по 4 × 4 × 4 клетки: луч перешагивает такой блок целиком. Больше половины сосуда обычно – прозрачный воздух.
@group(0) @binding(1) var skin: texture_3d<f32>;
@group(0) @binding(2) var haze: texture_3d<f32>;
@group(0) @binding(3) var hollow: texture_storage_3d<rgba16float, write>; // единица – блок пуст
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (any(id >= textureDimensions(hollow))) { return; } let n = vec3i(textureDimensions(skin)); let from_ = vec3i(id) * 4;
  // Туман между клетками сглажен, поэтому смотрим его на клетку дальше края.
  for (var z = -1; z < 5; z++) { for (var y = -1; y < 5; y++) { for (var x = -1; x < 5; x++) {
    let o = vec3i(x, y, z); let c = from_ + o; if (any(c < vec3i(0)) || any(c >= n)) { continue; }
    if (textureLoad(haze, c, 0).x > 0.01 || (all(o >= vec3i(0)) && all(o < vec3i(4)) && textureLoad(skin, c, 0).w != 1)) { textureStore(hollow, id, vec4f(0)); return; }
  } } }
  textureStore(hollow, id, vec4f(1));
}
