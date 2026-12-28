// Собирает лучи в карту: сначала вдоль строк, потом вдоль столбцов. Глаз помнит свет около 0,1 с, поэтому новое подмешивается к прошлому.
override keeps: f32; override down: bool;
@group(0) @binding(6) var was: texture_2d_array<f32>;
// Окно – четыре луча в каждую сторону: на ровном месте сумма точно единица, шума нет.
@group(0) @binding(7) var<storage, read_write> heap: array<u32>; // лучи, за ними – собранное по строкам
@group(0) @binding(8) var<storage, read_write> first: array<f32>;
@group(0) @binding(9) var map: texture_storage_2d_array<rgba16float, write>;
@compute @workgroup_size(8, 8) fn main(@builtin(global_invocation_id) id: vec3u) {
  let n = i32(eye.rays); if (id.x >= u32(n) || id.y >= u32(n)) { return; } let c = vec2i(id.xy); let all = n * n; let own = c.x + n * c.y;
  var near = vec3u(0); var far = vec3u(0);
  for (var k = -2; k <= 2; k++) {
    let q = clamp(c + select(vec2i(k, 0), vec2i(0, k), down), vec2i(2), vec2i(n - 3)); let i = (q.x + n * q.y + select(0, all, down)) * 6; let w = select(2u, 1u, abs(k) == 2);
    near += w * vec3u(heap[i], heap[i + 1], heap[i + 2]); far += w * vec3u(heap[i + 3], heap[i + 4], heap[i + 5]);
  }
  if (!down) { let i = (own + all) * 6; for (var k = 0; k < 3; k++) { heap[i + k] = near[k]; heap[i + 3 + k] = far[k]; } return; }
  // Вес окна 8 × 8, лучей четверть: 64 / 4 = 16. Первые кадры – простое среднее всех, что были.
  let part = min(keeps, eye.beat / (eye.beat + 1));
  textureStore(map, c, 0, vec4f(mix(vec3f(near) / (16 * 1024), textureLoad(was, c, 0, 0).rgb, part), first[own + 3 * all]));
  textureStore(map, c, 1, vec4f(mix(vec3f(far) / (16 * 1024), textureLoad(was, c, 1, 0).rgb, part), first[own]));
}
