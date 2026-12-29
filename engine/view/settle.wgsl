// Собирает лучи в карту: сначала вдоль строк, потом вдоль столбцов. Глаз помнит свет около 0,1 с, поэтому новое подмешивается к прошлому.
override keeps: f32; override down: bool;
@group(0) @binding(6) var was: texture_2d_array<f32>;
// Окно – четыре луча в каждую сторону: на ровном месте сумма точно единица, шума нет.
@group(0) @binding(7) var<storage, read_write> heap: array<u32>; // лучи, за ними – собранное по строкам
@group(0) @binding(8) var<storage, read_write> first: array<f32>;
@group(0) @binding(9) var map: texture_storage_2d_array<rgba16float, write>;
// Соседние клетки складывают почти одни и те же лучи: читаем их один раз на всю пачку, с каймой по два с каждого края.
const PACK = 8; const RIM = PACK + 4; const FAR = 96; // RIM × PACK
var<workgroup> near_: array<vec3u, FAR>; var<workgroup> far_: array<vec3u, FAR>;
@compute @workgroup_size(PACK, PACK) fn main(@builtin(global_invocation_id) id: vec3u, @builtin(workgroup_id) pack: vec3u, @builtin(local_invocation_id) l: vec3u, @builtin(local_invocation_index) turn: u32) {
  let n = i32(eye.rays); let all = n * n;
  for (var k = i32(turn); k < FAR; k += PACK * PACK) {
    let o = vec2i(k % RIM - 2, k / RIM); let q = clamp(vec2i(pack.xy) * PACK + select(o, o.yx, down), vec2i(2), vec2i(n - 3)); let i = (q.x + n * q.y + select(0, all, down)) * 6;
    near_[k] = vec3u(heap[i], heap[i + 1], heap[i + 2]); far_[k] = vec3u(heap[i + 3], heap[i + 4], heap[i + 5]);
  }
  workgroupBarrier(); if (id.x >= u32(n) || id.y >= u32(n)) { return; }
  let c = vec2i(id.xy); let own = c.x + n * c.y; let at = select(vec2i(l.xy), vec2i(l.yx), down); var near = vec3u(0); var far = vec3u(0);
  for (var k = 0; k < 5; k++) { let i = at.x + k + RIM * at.y; let w = select(2u, 1u, k % 4 == 0); near += w * near_[i]; far += w * far_[i]; }
  if (!down) { let i = (own + all) * 6; for (var k = 0; k < 3; k++) { heap[i + k] = near[k]; heap[i + 3 + k] = far[k]; } return; }
  // Вес окна 8 × 8, лучей четверть: 64 / 4 = 16. Первые кадры – простое среднее всех, что были.
  let part = min(keeps, eye.beat / (eye.beat + 1));
  textureStore(map, c, 0, vec4f(mix(vec3f(near) / (16 * 1024), textureLoad(was, c, 0, 0).rgb, part), first[own + 3 * all]));
  textureStore(map, c, 1, vec4f(mix(vec3f(far) / (16 * 1024), textureLoad(was, c, 1, 0).rgb, part), first[own]));
}
