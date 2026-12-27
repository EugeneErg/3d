// Поверхность для картинки – та же, что у физики: наполненность, усреднённая по соседям. Физику только читает.
struct Field { cells: vec3u, size: f32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> flow: array<vec4f>;
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(3) var<storage, read_write> skin: array<vec2f>; // наполненность; сколько в клетке пузырей
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; }
  let m = field.cells + 1u; var sum = 0f; var n = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o;
    if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
    let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z));
    if (room[j].x == 1) { continue; }
    let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    sum += w * min(flow[j].w, 1f); n += w;
  }
  skin[c.x + field.cells.x * (c.y + field.cells.y * c.z)] = vec2f(sum / max(n, 1f), room[c.x + m.x * (c.y + m.y * c.z)].z);
}
