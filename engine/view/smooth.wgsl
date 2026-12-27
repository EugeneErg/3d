// Сглаживание глубины на экране (узкий диапазон, Truong и Yuksel, 2018). Физику не трогает.
@group(0) @binding(1) var deep: texture_2d<f32>;
@vertex fn vs(@builtin(vertex_index) i: u32) -> @builtin(position) vec4f { return sheet(i); }
@fragment fn fs(@builtin(position) at: vec4f) -> @location(0) f32 {
  let c = vec2i(at.xy); let z = textureLoad(deep, c, 0).x;
  if (z <= 0) { return 0f; }
  let reach = clamp(eye.radius * 3.2 * eye.screen.y / (2 * eye.lens * z), 2f, 28f);
  let skip = i32(ceil(reach / 10)); let n = i32(reach) / skip;
  let edge = eye.radius * 5; let hold = eye.radius * 1.2; let way = vec2i(eye.sweep) * skip;
  var sum = z; var w = 1f;
  for (var k = 1; k <= n; k++) {
    let t = f32(k * skip) / reach; let g = exp(-2.5 * t * t);
    let a = textureLoad(deep, c + way * k, 0).x; let b = textureLoad(deep, c - way * k, 0).x;
    // Чужая жидкость впереди и пустота в счёт не идут, дальняя придерживается.
    if (a > z - edge) { sum += g * min(a, z + hold); w += g; }
    if (b > z - edge) { sum += g * min(b, z + hold); w += g; }
  }
  return sum / w;
}
