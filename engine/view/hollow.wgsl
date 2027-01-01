// Однородное крупно, по 4 × 4 × 4 клетки: такой блок луч перешагивает целиком. Больше половины сосуда обычно – прозрачный воздух, а в глубине одна вода.
@group(0) @binding(1) var skin: texture_3d<f32>;
@group(0) @binding(2) var haze: texture_3d<f32>;
@group(0) @binding(3) var hollow: texture_storage_3d<rgba16float, write>; // 1 – во всём блоке пусто, 2 – во всём жидкость и ни одной стенки, 0 – по-разному
// Стенка для пустого луча не преграда, её рисуют листом стекла, а вода у неё кончается.
fn kind(c: vec3i) -> f32 { let s = textureLoad(skin, c, 0); return select(s.w, 0f, s.z > 0 || (s.w == 2 && s.y > 0.5)); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (any(id >= textureDimensions(hollow))) { return; } let n = vec3i(textureDimensions(skin)); let from_ = vec3i(id) * 4; let same = kind(from_); var one = same == 1 || same == 2;
  // Туман между клетками сглажен, поэтому смотрим его на клетку дальше края.
  for (var z = -1; z < 5 && one; z++) { for (var y = -1; y < 5; y++) { for (var x = -1; x < 5; x++) {
    let o = vec3i(x, y, z); let c = from_ + o; if (any(c < vec3i(0)) || any(c >= n)) { continue; }
    if ((same == 1 && textureLoad(haze, c, 0).x > 0.01) || (all(o >= vec3i(0)) && all(o < vec3i(4)) && kind(c) != same)) { one = false; }
  } } }
  textureStore(hollow, id, vec4f(select(0f, same, one)));
}
