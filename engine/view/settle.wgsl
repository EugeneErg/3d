// Собирает лучи в карту. Глаз помнит свет около 50 мс, поэтому новое подмешивается к прошлому.
override keeps: f32;
@group(0) @binding(6) var was: texture_2d_array<f32>;
// Окно – те же шестнадцать лучей: на ровном месте сумма точно единица, шума нет.
@group(0) @binding(7) var<storage, read> heap: array<u32>;
@group(0) @binding(8) var<storage, read> first: array<f32>;
@group(0) @binding(9) var map: texture_storage_2d_array<rgba16float, write>;
@compute @workgroup_size(8, 8) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = i32(eye.rays); if (id.x >= u32(n) || id.y >= u32(n)) { return; }
  var near = vec3f(0); var far = vec3f(0);
  for (var y = -2; y <= 2; y++) { for (var x = -2; x <= 2; x++) {
    let q = clamp(vec2i(id.xy) + vec2i(x, y), vec2i(2), vec2i(n - 3)); let i = u32(q.x + n * q.y) * 6u; let w = select(1f, 0.5, abs(x) == 2) * select(1f, 0.5, abs(y) == 2);
    near += w * vec3f(f32(heap[i]), f32(heap[i + 1u]), f32(heap[i + 2u])); far += w * vec3f(f32(heap[i + 3u]), f32(heap[i + 4u]), f32(heap[i + 5u]));
  } }
  let c = vec2i(id.xy); let part = select(0f, keeps, eye.beat > 0);
  textureStore(map, c, 0, vec4f(mix(near / (16 * 1024), textureLoad(was, c, 0, 0).rgb, part), first[id.x + u32(n) * id.y + 3 * u32(n * n)]));
  textureStore(map, c, 1, vec4f(mix(far / (16 * 1024), textureLoad(was, c, 1, 0).rgb, part), first[id.x + u32(n) * id.y]));
}
