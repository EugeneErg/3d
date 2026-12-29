// Сколько света гасит туман в каждой клетке и сколько его туда доходит от источника. Физику только читает.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32, spare: vec2f, to: vec3f, near: f32, middle: vec3f } // куда от середины до источника и единица на расстояние
struct Mix { kg: array<f32, 8>, heat: f32, spare: array<f32, 3> }
struct Cell { body: Mix, film: Mix, grain: Mix }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> cells: array<Cell>;
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(3) var haze: texture_storage_3d<rgba16float, write>;
fn sum(kg: array<f32, 8>) -> f32 { var s = 0f; for (var k = 0; k < 8; k++) { s += kg[k]; } return s; }
// Сколько капли гасят на метре: вдвое больше своего сечения; размер – сколько воды на пылинку.
fn stops(c: vec3u) -> f32 {
  let m = field.cells + 1u; let i = c.x + m.x * (c.y + m.y * c.z); if (room[i].x == 1) { return 0f; }
  let kg = max(sum(cells[i].grain.kg), 0f) / (field.size * field.size * field.size); if (kg <= 1e-7) { return 0f; }
  return 1.5 * kg / (field.density * max(pow(kg / (field.dust * 4.19 * field.density), 0.33333), 1e-7));
}
// Сколько света в среднем по самой клетке: у входа весь, к выходу убывает.
fn within(stops: f32) -> f32 { return select(1 - 0.5 * stops, (1 - exp(-stops)) / stops, stops > 0.001); }
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; }
  let own = stops(c); var way = 0f; let x = (vec3f(c) + 0.5) * field.size; let d = normalize(field.to + (field.middle - x) * field.near);
  if (own > 0) { for (var k = 1; k < 24; k++) { let q = vec3f(c) + 0.5 + d * f32(k) * 1.5; if (any(q < vec3f(0)) || any(q >= vec3f(field.cells))) { break; } way += stops(vec3u(q)); } }
  // Вбок капли отклоняют мало, вперёд много.
  textureStore(haze, c, vec4f(own, exp(-0.15 * 1.5 * field.size * way) * within(0.15 * field.size * own), 0, 0));
}
