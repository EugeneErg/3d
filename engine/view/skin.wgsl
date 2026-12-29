// Поверхность для картинки – та же, что у физики: наполненность, усреднённая по соседям. Физику только читает.
struct Field { cells: vec3u, size: f32 }
@group(0) @binding(0) var<uniform> field: Field;
@group(0) @binding(1) var<storage, read> seen: array<vec4f>; // w – наполненность
@group(0) @binding(2) var<storage, read> room: array<vec4f>;
@group(0) @binding(4) var<storage, read> clump: array<i32>; // COUNT – сколько в клетке частиц, держащих форму
@group(0) @binding(5) var<storage, read> flow: array<vec4f>; // w – сколько всего в клетке
@group(0) @binding(3) var skin: texture_storage_3d<rgba16float, write>; // наполненность, стенка ли, доля держащего форму, что точно во всей клетке: 1 – пусто, 2 – жидкость, 3 – твёрдое, 4 – край большой воды, а брызг и твёрдого рядом нет, 0 – смотреть подробно
@group(0) @binding(6) var<storage, read_write> near: array<i32>; // см. fine: одиннадцать на клетку
// Какая доля вещества вокруг держит форму. Там, где больше половины, поверхность рисует оно само.
const HALF = 4; // частиц в клетке: полная – восемь
fn firmAt(c: vec3u) -> f32 {
  let m = field.cells + 1u; var firm = 0f; var all = 0f;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
    let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); if (room[j].x == 1) { continue; } let w = f32((2 - abs(o.x)) * (2 - abs(o.y)) * (2 - abs(o.z)));
    firm += w * f32(clump[j * WIDTH + COUNT]) / 8; all += w * flow[j].w;
  }
  return clamp(firm / max(all, 0.001), 0f, 1f);
}
@compute @workgroup_size(4, 4, 4) fn main(@builtin(global_invocation_id) c: vec3u) {
  if (any(c >= field.cells)) { return; }
  let m = field.cells + 1u; let i = c.x + m.x * (c.y + m.y * c.z);
  var full = seen[i].w; let wall = room[i].x == 1;
  // Вода прилегает к стенке: в самой стенке берём то же, что рядом с ней, иначе край воды у стекла заваливался бы.
  if (wall) {
    full = 0; var near = 9;
    for (var k = 0; k < 27; k++) {
      let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let q = vec3i(c) + o; let far = abs(o.x) + abs(o.y) + abs(o.z);
      if (far > near || any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
      let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); if (room[j].x == 1) { continue; }
      full = select(max(full, seen[j].w), seen[j].w, far < near); near = far;
    }
  }
  // Луч не станет вглядываться туда, где вокруг всё одинаково.
  let own = (c.x + field.cells.x * (c.y + field.cells.y * c.z)) * YARD; var low = 1f; var high = 0f; var firm = 0; var least = 1000; let busy = near[own] & 1;
  for (var k = 0; k < 27; k++) {
    let q = vec3i(c) + vec3i(k % 3, (k / 3) % 3, k / 9) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { continue; }
    let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); if (room[j].x == 1) { continue; } low = min(low, seen[j].w); high = max(high, seen[j].w); let n = clump[j * WIDTH + COUNT]; firm += n; least = min(least, n);
  }
  var sure = 0f; if (busy == 0 && firm == 0) { sure = 4; if (high < 0.5) { sure = 1; } else if (low > 0.501) { sure = 2; } }
  if (least >= HALF && !wall) { sure = 3; } // твёрдое и здесь, и во всех соседних
  textureStore(skin, c, vec4f(min(full, 1f), f32(wall), select(0f, firmAt(c), firm > 0), sure));
  if (near[own] != 0) { near[own] = busy * 2; for (var k = 1u; k < YARD; k++) { near[own + k] = 0; } }
}
