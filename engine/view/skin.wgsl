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
// Соседей смотрит каждая клетка пачки, и соседи эти почти одни и те же: читаем их один раз на всю пачку, с каймой в клетку.
const PACK = 4; const RIM = PACK + 2; const FAR = 216; // RIM в кубе
override bodies: bool; // твёрдое здесь – тела со своей формой, рисуют их отдельно; вода идёт сквозь них на своём уровне, см. ways/gpu/level
var<workgroup> full_: array<f32, FAR>; var<workgroup> firm_: array<i32, FAR>; // наполненность; сколько в клетке держащих форму: NONE – клетки нет, WALLED – стенка
const NONE = -2; const WALLED = -1;
fn at(l: vec3i) -> i32 { return l.x + 1 + RIM * (l.y + 1 + RIM * (l.z + 1)); }
@compute @workgroup_size(PACK, PACK, PACK) fn main(@builtin(global_invocation_id) c: vec3u, @builtin(workgroup_id) pack: vec3u, @builtin(local_invocation_id) l: vec3u, @builtin(local_invocation_index) turn: u32) {
  let m = field.cells + 1u;
  for (var k = i32(turn); k < FAR; k += PACK * PACK * PACK) {
    let q = vec3i(pack) * PACK + vec3i(k % RIM, (k / RIM) % RIM, k / (RIM * RIM)) - 1; if (any(q < vec3i(0)) || any(q >= vec3i(field.cells))) { firm_[k] = NONE; continue; }
    let j = u32(q.x) + m.x * (u32(q.y) + m.y * u32(q.z)); full_[k] = seen[j].w;
    firm_[k] = select(clump[j * WIDTH + COUNT], WALLED, room[j].x == 1);
  }
  workgroupBarrier(); if (any(c >= field.cells)) { return; }
  // Луч не станет вглядываться туда, где вокруг всё одинаково. Вода прилегает к стенке: в самой стенке берём то же, что рядом с ней, иначе край воды у стекла заваливался бы.
  let me = at(vec3i(l)); let wall = firm_[me] == WALLED; var full = select(full_[me], 0f, wall); var near_ = 9;
  let own = (c.x + field.cells.x * (c.y + field.cells.y * c.z)) * YARD; var low = 1f; var high = 0f; var firm = 0; var least = 1000; let busy = near[own] & 1;
  for (var k = 0; k < 27; k++) {
    let o = vec3i(k % 3, (k / 3) % 3, k / 9) - 1; let i = at(vec3i(l) + o); let n = firm_[i]; if (n < 0) { continue; } let f = full_[i];
    low = min(low, f); high = max(high, f); firm += n; least = min(least, n);
    if (wall) { let far = abs(o.x) + abs(o.y) + abs(o.z); if (far <= near_) { full = select(max(full, f), f, far < near_); near_ = far; } }
  }
  var sure = 0f; if (busy == 0 && firm == 0) { sure = 4; if (high < 0.5) { sure = 1; } else if (low > 0.501) { sure = 2; } }
  if (least >= HALF && !wall && !bodies) { sure = 3; } // твёрдое и здесь, и во всех соседних
  textureStore(skin, c, vec4f(min(full, 1f), f32(wall), select(0f, firmAt(c), firm > 0 && !bodies), sure));
  if (near[own] != 0) { near[own] = busy * 2; for (var k = 1u; k < YARD; k++) { near[own + k] = 0; } }
}
