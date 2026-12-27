// Поверхность для картинки – та же, что у физики: наполненность, усреднённая по соседям. Физику только читает.
struct Field { cells: vec3u, size: f32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> seen: array<vec4f>; // w – наполненность
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(4) var<storage, read> clump: array<i32>; // вторая из 24 – сколько в клетке частиц, держащих форму
@group(0) @binding(3) var skin: texture_storage_3d<rgba16float, write>; // наполненность, стенка ли, доля держащего форму
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; }
  let m = field.cells + 1u; let i = c.x + m.x * (c.y + m.y * c.z);
  var full = seen[i].w; var firm = f32(clump[i * 24u + 1u]); let wall = room[i].x == 1;
  // Вода прилегает к стенке: в самой стенке берём то же, что рядом с ней, иначе край воды у стекла заваливался бы.
  if (wall) {
    full = 0; var near = 9;
    for (var k = 0; k < 27; k++) {
      let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o; let far = abs(o.x) + abs(o.y) + abs(o.z);
      if (far > near || any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
      let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); if (room[j].x == 1) { continue; }
      full = select(max(full, seen[j].w), seen[j].w, far < near); firm = select(max(firm, f32(clump[j * 24u + 1u])), f32(clump[j * 24u + 1u]), far < near); near = far;
    }
  }
  textureStore(skin, c, vec4f(min(full, 1f), f32(wall), min(firm / 6, 1f), 0));
}
