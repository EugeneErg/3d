// Сколько света гасит туман в каждой клетке и сколько его туда доходит сверху. Физику только читает.
struct Field { cells: vec3u, size: f32, dust: f32, density: f32 }
struct Mix { kg: array<f32, 8>, heat: f32, spare: array<f32, 3> }
struct Cell { body: Mix, film: Mix, grain: Mix }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> cells: array<Cell>;
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(3) var haze: texture_storage_3d<rgba16float, write>;
fn sum(kg: array<f32, 8>) -> f32 { var s = 0f; for (var k = 0; k < 8; k++) { s += kg[k]; } return s; }
@compute @workgroup_size(8, 8) fn main(@builtin(global_invocation_id) id: vec3u) {
  if (id.x >= field.cells.x || id.y >= field.cells.z) { return; }
  let m = field.cells + 1u; var light = 1f; let s3 = field.size * field.size * field.size;
  for (var n = 0u; n < field.cells.y; n++) {
    let y = field.cells.y - 1u - n; let i = id.x + m.x * (y + m.y * id.y);
    let c = select(max(sum(cells[i].grain.kg), 0f) / s3, 0f, room[i].x == 1);
    // Капли гасят вдвое больше своего сечения; размер – сколько воды на пылинку.
    let r = pow(c / (field.dust * 4.19 * field.density), 0.33333);
    let stops = select(0f, 1.5 * c / (field.density * max(r, 1e-7)), c > 1e-7);
    let before = light; light *= exp(-stops * 0.15 * field.size); // вбок капли отклоняют мало, вперёд много
    textureStore(haze, vec3u(id.x, y, id.y), vec4f(stops, 0.5 * (before + light), 0, 0));
  }
}
